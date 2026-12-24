#define RT_FILE_CHUNK_HELPERS // 2026-12-18 (iteration 267): the real File::Skip / File::Error for LoadTga (see rallytrophy.h); every function of this file measured unchanged
// Merged translation unit (0x4aaca0..0x4ac9xx): former unk_4aaca0.cpp + unk_4ab010.cpp + unk_4ab910.cpp.
// 2026-12-14 (iteration 160, TU merge test): the three files are one original source file (an image module).
// Evidence: 0x50216c is a pointer variable (-> "Out of memory" at 0x502190) referenced only from this range
// (0x4aad85 Create, 7x in 0x4ab010, 0x4ab7bd/0x4ab95e FUN_004ab910, 0x4ac0e3/0x4ac2fb FUN_004abf30), so one file-static
// serves all of them; the TU's .data block is contiguous: ptr 0x50216c, "Bugbear Entertainment Ltd. " 0x502170 (used by
// FUN_004ac730), "Out of memory" 0x502190, "Bitmap not loaded" 0x5021a0 (FUN_004abf30), "Trying to downsample..." 0x5021b4
// (0x4ad02e, inside the 0x4acd60 function: that file may belong to the same TU, untested). Merged with the extern
// PTR_s_Out_of_memory_0050216c everything measured identical (all exact functions exact, same bytes); with the single
// static `outOfMemory` (AStr takes `const char* const&`): FUN_004ab910 53 -> 51 differing bytes (insdiff --norm 8 -> 4:
// the edi/esi string-pointer swap is gone), FUN_004abf30 478 -> 474 (110 -> 102), ConvertImageFormat 335 -> 331 lines.
// 2026-12-14 (iteration 161, TU question): the former unk_4acd60.cpp functions at 0x4acd60 Downsample, 0x4ad110 Blit and 0x4ad1d0 FUN_004ad1d0 were appended
// (their file kept only WrappedGlyphFont::PrintWrapped 0x4aa690, which lies inside the font TU unk_4aa430 and is not part of this range).
// Evidence: 0x4ac920+1080 -> 0x4acd60 and 0x4acd60..0x4ade40 are contiguous with no unaccounted bytes; the "Trying to downsample..." literal 0x5021b4 (used at 0x4ad02e)
// follows "Bitmap not loaded" 0x5021a0 with no gap and ends at 0x5021e8, where the next used block starts (vertexbuffer messages of 0x4ae4b0); no function of
// 0x4acd60..0x4ade40 touches any other .data address; Downsample calls only this module (0x4ab910, ConvertImageFormat 0x4ab010). Weak points: the literals are COMDATs
// (ordering in the PE is not first-use order, so adjacency alone cannot exclude a data-less TU in between) and 0x4ad1d0 (OBB overlap test, called from game code
// 0x40a967/0x458637/0x481f0c/0x48f5b4) has no data reference at all, so its membership rests on contiguity only. Merged: every exact function stays exact, the NONMATCHING
// sizes and insdiff --norm counts are unchanged (ConvertImageFormat 1241 bytes/333 lines, FUN_004ab910 51/6, FUN_004abf30 474/104, FUN_004ac920 886/6, FUN_004ad1d0 21/8).
#include <string.h>
#include <string>
#include "xstring_rep.h"         // 2026-12-17 (iteration 261): AStr / CStr's shared std::string part
#include <stdexcept>
#include "rallytrophy.h"
#include "unk_4aaca0.h"
#include "unk_4ab010.h"
#include "unk_4ab910.h"
#include <math.h>
#include "unk_4acd60.h"
#include "unk_481390.h"

// File-static in the original TU (0x50216c): an extern pointer gives the strlen copy the other register.
// 2026-12-14 merge review: adopted. This resolves the open outOfMemory question (NOTES iteration 85 / 155): the earlier objection was that a second file-static in a separate file is a different object; in the merged TU there is one static, it resolves to 0x50216c (reloccheck 0 definite), and the original's references to it all come from this TU.
// 2026-12-14 merge review (iteration 161): adopted Downsample 0x4acd60 (uses the pool string 0x5021b4) and Blit 0x4ad110 (image code, contiguous); FUN_004ad1d0 (an OBB overlap test called from game code, no data references: contiguity only) and its BoxWorldPoint helper stay in src/unk_4acd60.cpp with PrintWrapped. All bytes identical to before.
static const char* outOfMemory = "Out of memory";
extern "C" int __cdecl fun_004aac50(int fmt);
// 2026-12-18 (iteration 269): fun_004ab910 was DecodeArgb32 under a second name (the VidImage* alias Copy / Resize / Downsample called);
// every caller calls DecodeArgb32 (include/unk_4ab910.h) now. Old line:
#if 0
extern "C" unsigned int* __fastcall fun_004ab910(VidImage* p);
#endif
struct CvtTwin { void Conv(unsigned fmt); };
// 2026-12-18 (iteration 269): ConvertImageFormat takes the VidImage (the ImgW5 view is retired), so the twin aliases its new name. Old line:
#if 0
#pragma comment(linker, "/alternatename:?Conv@CvtTwin@@QAEXI@Z=?ConvertImageFormat@@YIXPAUImgW5@@HI@Z")
#endif
#pragma comment(linker, "/alternatename:?Conv@CvtTwin@@QAEXI@Z=?ConvertImageFormat@@YIXPAVVidImage@@HI@Z")

// FUNCTION: RALLYTROPHY 0x4aac50
int __cdecl PixelFormatBytes(unsigned v)
{
    switch (v) {
    case 1: case 2: case 5: case 6: return 2;
    case 3: return 3;
    case 4: case 7: return 4;
    case 0: return 1;
    default: return 1;
    }
}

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
// 2026-12-18 (iteration 268): the argument is the file name and the loader is VidImage::LoadTga (was `int a` / Sub4abf30(a); previous text: commit fcea41e).
VidImage* VidImage::Init1(const char* fileName)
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
    LoadTga(fileName);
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
        data = (unsigned char*)operator new(rowBytes * h);
        if (data==0) {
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
// 2026-12-18 (iteration 269): the convert branch calls DecodeArgb32 (was the fun_004ab910 alias of the same function; previous text: commit 403cd46). Same bytes.
VidImage* VidImage::Copy(VidImage* src, char convert)
{
    Base();
    width = src->width;
    height = src->height;
    palette = 0;
    if (convert) {
        data = (unsigned char*)DecodeArgb32(src);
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
    data = (unsigned char*)operator new(px * rows * w);
    unsigned char* from = src->data;
    unsigned char* to = data;
    for (int y = rows; y > 0; y--) {
        memcpy(to, from, rowBytes);
        to += rowBytes;
        from += src->pitch;
    }
    if (src->palette) {
        palette = (unsigned char*)operator new(0x300);
        memcpy(palette, src->palette, 0x300);
    }
    return this;
}

// FUNCTION: RALLYTROPHY 0x4aafa0
void VidImage::Free()
{
    operator delete(data);
    operator delete(palette);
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


// Image format conversion (0x4ab010): decodes to 32-bit via 0x4ab910, repacks to the requested format.

// 2026-12-18 (iteration 269): DecodeArgb32 is declared once, in include/unk_4ab910.h, on VidImage (was this second extern on the ImgW5 view). Old line:
#if 0
extern unsigned int* __fastcall DecodeArgb32(ImgW5* img, int unused);
#endif
void* __cdecl operator new(unsigned int bytes);
extern void __cdecl PoolFree(void* p);              // 0x4bd000 (operator delete)

// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-17 (iteration 261): the allocator/ptr/len/res members, Refcnt and TidyIn are the shared XStringRep (include/xstring_rep.h).
#if 0 // 2026-12-17 (iteration 261): XStringRep base. Old lines:
struct AStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
#endif
struct AStr : XStringRep {
    void Assign(const char* s, unsigned int n);
#if 0 // 2026-12-17 (iteration 261): XStringRep base. Old line:
    AStr(const char* const& s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { ptr = 0; len = 0; res = 0; Assign(s, strlen(s)); }
#endif
    AStr(const char* const& s, const std::allocator<char>& al = std::allocator<char>()) : XStringRep(al) { ptr = 0; len = 0; res = 0; Assign(s, strlen(s)); }
    // 2026-12-17 (iteration 260): BEHAVIOUR FIX: the destructor is std::string's (`~basic_string() {_Tidy(true); }`, _Tidy
    // expanded): the empty one never freed the throw's string temporary when the unwind funclet ran it (the original's funclets
    // jump to the std::string destructor 0x430720). Bytes of every function in the file unchanged; ehcheck --nonmatching: the
    // state-12 funclet finding is gone. Old line:
#if 0
    ~AStr() {}
#endif
    ~AStr() { TidyIn(true); }
#if 0 // 2026-12-17 (iteration 261): now XStringRep's (include/xstring_rep.h). Old lines:
    unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }   // xstring's _Refcnt
    void TidyIn(bool built)                                              // xstring's _Tidy, expanded
    {
        if (!built || ptr == 0)
            ;
        else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255)
            alloc.deallocate(ptr - 1, res + 2);
        else
            --Refcnt(ptr);
        ptr = 0, len = 0, res = 0;
    }
#endif
};
#pragma comment(linker, "/alternatename:?Assign@AStr@@QAEXPBDI@Z=?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z")
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-17 (iteration 261): the allocator/ptr/len/res members, Refcnt and TidyIn are the shared XStringRep (include/xstring_rep.h).
#if 0 // 2026-12-17 (iteration 261): XStringRep base. Old lines:
struct CStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
#endif
struct ImgString : XStringRep {
    bool Grow(unsigned int n, bool trim);
    void Eos(unsigned int n);
#if 0 // 2026-12-17 (iteration 261): XStringRep base. Old line:
    CStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) {
#endif
    ImgString(const char* s, const std::allocator<char>& al = std::allocator<char>()) : XStringRep(al) {
        ptr = 0; len = 0; res = 0;
        unsigned int n = strlen(s);
        if (Grow(n, true)) { memcpy(ptr, s, n); Eos(n); }
    }
    // 2026-12-17 (iteration 260): BEHAVIOUR FIX: the destructor is std::string's (`~basic_string() {_Tidy(true); }`, _Tidy
    // expanded): the empty one never freed the throw's string temporary when the unwind funclet ran it (the original's funclets
    // jump to the std::string destructor 0x430720). Bytes of every function in the file unchanged; ehcheck --nonmatching: the
    // state-12 funclet finding is gone. Old line:
#if 0
    ~CStr() {}
#endif
    ~ImgString() { TidyIn(true); }
#if 0 // 2026-12-17 (iteration 261): now XStringRep's (include/xstring_rep.h). Old lines:
    unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }   // xstring's _Refcnt
    void TidyIn(bool built)                                              // xstring's _Tidy, expanded
    {
        if (!built || ptr == 0)
            ;
        else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255)
            alloc.deallocate(ptr - 1, res + 2);
        else
            --Refcnt(ptr);
        ptr = 0, len = 0, res = 0;
    }
#endif
};
#pragma comment(linker, "/alternatename:?Grow@ImgString@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Eos@ImgString@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
// Bytes per row of a packed image, rounded up to whole bytes.
static inline int RowBytes(int bpp, int width) { return (bpp * width + 7) >> 3; }
// Pixel format code with its byte and bit depth.
// 2026-12-18 (iteration 269): SetFormat and the ALLOC macros below write VidImage members (format / bpp / bits, data), was the ImgW5 view's
// format / bytesPerPixel / bpp, pixels (previous text: commit 403cd46).
static inline void SetFormat(VidImage* img, int format, int bytesPerPixel, int bits) { img->format = format; img->bpp = bytesPerPixel; img->bits = bits; }
// One grey palette entry.
static inline void SetGrey(unsigned char* p, int i) { p[0] = (unsigned char)i; p[1] = (unsigned char)i; p[2] = (unsigned char)i; }
// Green channel of a 32-bit ARGB pixel, used as the grey level.
static inline unsigned char Green(unsigned int argb) { return (unsigned char)(argb >> 8); }
// Storage for a 256-entry RGB palette.
static inline unsigned char* NewPalette() { return (unsigned char*)operator new(0x300); }
// 2026-12-24 (tools/linkcheck.py): the ThrowInfo behind every throw here names .?AVruntime_error@std@@; was std::logic_error. Previous lines: commit acb60c81.
#define ALLOC0(d, T, n) d = (T*)operator new(n); img->data = (unsigned char*)d; if (!d) throw std::runtime_error(*(std::string*)&ImgString(outOfMemory))
#define ALLOC(d, T, n) d = (T*)operator new(n); img->data = (unsigned char*)d; if (!d) throw std::runtime_error(*(std::string*)&AStr(outOfMemory))

// 2026-12-14 (iteration 160, TU merge, ~8 compiles): now in the merged TU with the single file-static outOfMemory (the extern PTR_s_Out_of_memory_0050216c is gone): 2282/1241 bytes unchanged, insdiff --norm 335 -> 331 lines.
// FUNCTION: RALLYTROPHY 0x4ab010
// 2026-12-22 (iteration 304): EXACT (2302) with natural code; the attempt history is in the file named below. What differed: the old buffers and the
// 32-bit copy are freed with delete[] (operator delete, 0x4bd000), not PoolFree calls; format 10 sets the format before rowBytes, has no `h` local,
// and clears and walks img->data (through `row`); format 0 reads each pixel into `v` with `*sp++`. AStr / CStr stay: the real std::string throws
// still need more caller nodes (iteration 303). Previous lines: commit f290d75b.
// 2026-12-22 (iteration 304): ehcheck, open: the state 12 funclet calls ~CStr (same effect), the original std::string's destructor 0x430720.
// 2026-12-23 (iteration 332): ehcheck finding gone: the stand-in CStr is renamed ImgString (the name CStr resolved its destructor to the real
// char* wrapper's, 0x4bc8b0). Previous lines: commit b86f1ed4.
// History: analysis/history/unk_4aaca0.md
void __fastcall ConvertImageFormat(VidImage* img, int edx, unsigned int fmt)
{
    if (fmt == (unsigned int)img->format) return;
    unsigned int* src = DecodeArgb32(img);
#if 0 // 2026-12-18 (iteration 269): VidImage member name. Old line:
    PoolFree(img->pixels); // guess: extraout_ECX args; likely the old pixel/palette buffers
#endif
    delete[] img->data; // guess: extraout_ECX args; likely the old pixel/palette buffers
    delete[] img->palette;
    img->palette = 0;
    img->data = 0;
    int n;
    if (fmt == 1) {
        n = img->height * img->width;
        SetFormat(img, 1, 2, 16);
        unsigned short* d; ALLOC(d, unsigned short, n * 2);
        unsigned short* dd = d; unsigned int* sp = src;
        for (; n > 0; n--) {
            unsigned int v = *sp++;
            *dd++ = (unsigned short)((v >> 9) & 0x7c00 | (v >> 6) & 0x3e0 | (v >> 3) & 0x1f);
        }
        delete[] src;
    } else if (fmt == 2) {
        n = img->height * img->width;
        SetFormat(img, 2, 2, 16);
        unsigned short* d; ALLOC(d, unsigned short, n * 2);
        unsigned short* dd = d; unsigned int* sp = src;
        for (; n > 0; n--) {
            unsigned int v = *sp++;
            *dd++ = (unsigned short)((v >> 8) & 0xf800 | (v >> 5) & 0x7e0 | (v >> 3) & 0x1f);
        }
        delete[] src;
    } else if (fmt == 3) {
        n = img->height * img->width;
        SetFormat(img, 3, 3, 24);
        unsigned char* d; ALLOC(d, unsigned char, n * 3);
        unsigned char* dd = d; unsigned char* sb = (unsigned char*)src;
        for (; n > 0; n--) { *dd++ = *sb++; *dd++ = *sb++; *dd++ = *sb++; sb++; }
        delete[] src;
    } else if (fmt == 5) {
        img->format = fmt;
        n = img->height * img->width;
        img->bpp = 2; img->bits = 16;
        unsigned short* d; ALLOC(d, unsigned short, n * 2);
        unsigned short* dd = d; unsigned int* sp = src;
        for (; n > 0; n--) {
            unsigned int v = *sp++;
            *dd++ = (unsigned short)((v >> 6) & 0x3e0 | (v >> 3) & 0x1f | (v >> 16) & 0x8000 | (v >> 9) & 0x7c00);
        }
        delete[] src;
    } else if (fmt == 6) {
        img->format = fmt;
        n = img->height * img->width;
        img->bpp = 2; img->bits = 16;
        unsigned short* d; ALLOC(d, unsigned short, n * 2);
        unsigned short* dd = d; unsigned int* sp = src;
        for (; n > 0; n--) {
            unsigned int v = *sp++;
            *dd++ = (unsigned short)((v >> 16) & 0xf000 | (v >> 12) & 0xf00 | (v >> 8) & 0xf0 | (v >> 4) & 0xf);
        }
        delete[] src;
    } else if (fmt == 7) {
        SetFormat(img, 7, 4, 32);
        img->data = (unsigned char*)src;
    } else if (fmt == 10) {
        SetFormat(img, 10, 1, 1);
        int rowBytes = RowBytes(1, img->width);
        unsigned char* d; ALLOC(d, unsigned char, img->height * rowBytes);
        memset(img->data, 0, img->height * rowBytes);
        unsigned int* s = src;
        unsigned char* row = img->data;
        for (int y = img->height; y > 0; y--) {
            for (int x = 0; x < img->width; x++) {
                unsigned int v = *s++;
                if (v & 0x80000000)
                    row[x >> 3] |= (unsigned char)(1 << (x & 7));
            }
            row += rowBytes;
        }
        delete[] src;
    } else if (fmt == 0) {
        n = img->height * img->width;
        SetFormat(img, 0, 1, 8);
        unsigned char* d; ALLOC0(d, unsigned char, n);
        unsigned char* dd = d; unsigned int* sp = src;
        for (; n > 0; n--) { unsigned int v = *sp++; *dd++ = Green(v); }
        unsigned char* p = NewPalette();
        img->palette = p;
        for (int i = 0; i < 256; i++, p += 3) SetGrey(p, i);
        delete[] src;
    } else {
        SetFormat(img, 4, 4, 32);
        img->data = (unsigned char*)src;
    }
    img->pitch = RowBytes(img->bits, img->width);
}


void* __cdecl operator new(unsigned int bytes);
extern void __cdecl PoolFree(void*);
extern char __fastcall FileReadByte(void* file); // 0x4a5ec0 (src/file.cpp)
// 2026-12-14 (iteration 160, TU merge, ~8 compiles): merged TU + file-static outOfMemory (the earlier rejection is void: one TU, one static): 1556 bytes, 53 -> 51 differing, insdiff --norm 8 -> 4 lines; the edi/esi string-pointer swap is fixed, only the two epilogue reload orders are left.
// FUNCTION: RALLYTROPHY 0x4ab910
// 2026-12-22 (iteration 305): EXACT (1556) with natural code: the x loops read img->width (no `w` local) and case 0 reads img->palette in place (no `pal`).
// Two locals fewer put case 6's names in the next symbol block (from 256; before, 225), so the sort keys of a and g wrap at 16 bits and the OR order is
// r, a, g (computed from traces of the old text and of a variant with one name fewer). The two row-end reload orders are web-number order; this text was
// found by a variant scan, not computed. Previous lines: commit 43e1adac.
// History: analysis/history/unk_4aaca0.md
unsigned int* __fastcall DecodeArgb32(VidImage* img)
{
    unsigned int* result = (unsigned int*)operator new(img->width*img->height*4);
    int h = img->height;
    if (!result) throw std::runtime_error(std::string(outOfMemory));
    unsigned int* d = result;
    switch (img->format) {
    case 0: {
        unsigned char* row=img->data;
        for (; h>0; --h, row+=img->pitch)
            for (int x=0; x<img->width; ++x) {
                int i=row[x]*3;
                *d++=(((img->palette[i+2]|0xffffff00)<<8)|img->palette[i+1])<<8|img->palette[i];
            }
        break;
    }
    case 1: {
        unsigned char* row=img->data;
        for (; h>0; --h, row+=img->pitch) {
            unsigned short* s=(unsigned short*)row;
            for (int x=img->width; x>0; --x, ++s) {
                unsigned int v=*s, b=(v&31)<<3, g=(v&0x3e0)<<6, r=(v&0x7c00)<<9;
                *d++=((g&0x1fe000|r&0xffe0001f|b)>>5)|r|g|b|0xff000000;
            }
        }
        break;
    }
    case 2: {
        unsigned char* row=img->data;
        for (; h>0; --h, row+=img->pitch) {
            unsigned short* s=(unsigned short*)row;
            for (int x=0; x<img->width; ++x) {
                unsigned int v=s[x], b=(v&31)<<3, g=(v&0x7e0)<<5, r=(v&0xf800)<<8;
                *d++=((((g>>1)&0x1fe000)|(r&0xffe0001f)|b)>>5)|r|g|b|0xff000000;
            }
        }
        break;
    }
    case 3: {
        unsigned char* row=img->data;
        for (; h>0; --h, row+=img->pitch) {
            unsigned char* s=row;
            for (int x=img->width; x>0; --x, s+=3) *d++=(((s[2]|0xffffff00)<<8)|s[1])<<8|s[0];
        }
        break;
    }
    case 4: {
        unsigned char* row=img->data;
        for (; h>0; --h, row+=img->pitch) {
            unsigned int* s=(unsigned int*)row;
            for (int x=0; x<img->width; ++x) *d++=s[x]|0xff000000;
        }
        break;
    }
    case 5: {
        unsigned char* row=img->data;
        for (; h>0; --h, row+=img->pitch) {
            unsigned short* s=(unsigned short*)row;
            for (int x=img->width; x>0; --x, ++s) {
                unsigned int v=*s;
                unsigned int b=(v&31)<<3;
                unsigned int g=(v&0x3e0)<<6; b|=b>>5;
                unsigned int r=(v&0x7c00)<<9;
                g|=(g>>5)&0xff00;
                unsigned int a=v&0x8000;
                r|=(r>>5)&0xff0000;
                if (a) a=0xff000000;
                *d++=a|r|g|b;
            }
        }
        break;
    }
    case 6: {
        unsigned char* row=img->data;
        for (; h>0; --h, row+=img->pitch) {
            unsigned short* s=(unsigned short*)row;
            for (int x=0; x<img->width; ++x) {
                // 2026-12-22 (iteration 290): the alpha nibble as (v >> 12) << 28 and the nibble copies as (x >> 4) & byte mask; VC6 folds
                // them into the asm's `and 0xfffff000; shl 16` and into one shr of the masked sum (rotl(0xff000000, 4) = 0xf000000f is the
                // alpha mask there). Same bytes; the old spelling copied the folded masks. Previous text: commit a82c2e9.
                unsigned int v=s[x], b=(v&15)<<4, g=(v&0xf0)<<8, r=(v&0xf00)<<12, a=(v>>12)<<28;
                *d++=(((r>>4)&0xff0000)|((a>>4)&0xff000000)|((g>>4)&0xff00)|(b>>4))|a|r|g|b;
            }
        }
        break;
    }
    case 7: {
        unsigned char* row=img->data;
        for (; h>0; --h, row+=img->pitch) {
            unsigned int* s=(unsigned int*)row;
            for (int x=0; x<img->width; ++x) *d++=s[x];
        }
    }
    }
    return result;
}
// 2026-12-14 (iteration 160, TU merge, ~8 compiles): merged TU + file-static outOfMemory (same static as the rest of the file): 2034 bytes, 478 -> 474 differing, insdiff --norm 110 -> 102 lines; the other leads above are unchanged.
// FUNCTION: RALLYTROPHY 0x4abf30
// 2026-12-22 (iteration 303): EXACT (2034). The inline budget is 2 x the caller's node count (c2 0x107180fd, rules in NOTES iteration 303). The
// original's calls at the third throw need a count of 1727..1790 (tools/c2trace/inlsim.py); the old body had 1668, 1645 with the switch. Braced bodies,
// counted-up loops and explicit != 0 / == 0 tests give 1729 and no other code. With the calls right the rest was visible: `unsigned char top`,
// total = width * height, a `last` row index, step before row. Previous lines: commit 416f2662.
// History: analysis/history/unk_4aaca0.md
int VidImage::LoadTga(const char* name)
{
    File file(name,0xa1);
    if (file.Error()) { throw std::runtime_error(std::string("Bitmap not loaded")); }
    unsigned char header[18];
    unsigned char pixel[5];   // the original reserves this little; like it, an unvalidated bpp > 40 would overrun it
    file.Read(header,18);
    file.Skip(header[0]);
    int count=header[5]|header[6]<<8;
    switch (header[16]) {
    case 16: format=1; break;
    case 24: format=3; break;
    case 32: format=7; break;
    default: format=0; break;
    }
    if (header[2]==1 || header[2]==9) {
        palette=(unsigned char*)operator new(0x300);
        if (palette==0) { throw std::runtime_error(std::string(outOfMemory)); }
        unsigned char* p=palette+(header[3]|header[4]<<8)*3;
        switch (header[7]) {
        case 16: {
            for (int i=0; i<count; ++i, p+=3) {
                file.Read(pixel,2);
                unsigned int v=pixel[0]|pixel[1]<<8;
                p[0]=(unsigned char)(v<<3); p[1]=(v>>2)&0xf8; p[2]=(v>>7)&0xf8;
            }
            break;
        }
        case 24: {
            for (int i=0; i<count; ++i, p+=3) {
                file.Read(pixel,3);
                p[0]=pixel[0]; p[1]=pixel[1]; p[2]=pixel[2];
            }
            break;
        }
        case 32: {
            for (int i=0; i<count; ++i, p+=3) {
                file.Read(pixel,4);
                p[0]=pixel[0]; p[1]=pixel[1]; p[2]=pixel[2];
            }
        }
        }
    }
    width=header[12]|header[13]<<8;
    height=header[15]<<8|header[14];
    bits=header[16]; bpp=(bits+7)>>3;
    pitch=width*bpp;
    data=(unsigned char*)operator new(bpp*height*width);
    if (data==0) { throw std::runtime_error(std::string(outOfMemory)); }
    unsigned char top=(header[17]>>5)&1;
    if (header[2]==1 || header[2]==2) {
        if (top!=0) {
            file.Read(data,bpp*height*width);
        } else {
            unsigned char* row=data+(height-1)*pitch;
            int stride=pitch;
            for (int y=0; y<height; row-=stride, ++y) { file.Read(row,stride); }
        }
    } else if (header[2]==9) {
        int total=width*height;
        int x=0, done=0;
        unsigned char* row; int step;
        if (top!=0) { step=pitch; row=data; } else { int last=height-1; step=-pitch; row=data+last*pitch; }
        while (done<total) {
            char packet=FileReadByte(&file);
            if (packet&128) {
                int n=(packet&127)+1;
                done+=n;
                unsigned char v=FileReadByte(&file);
                for (int i=0; i<n; ++i) {
                    row[x++]=v;
                    if (x>=pitch) { x=0; row+=step; }
                }
            } else {
                int n=(packet&127)+1;
                done+=n;
                for (int i=0; i<n; ++i) {
                    row[x++]=FileReadByte(&file);
                    if (x>=pitch) { x=0; row+=step; }
                }
            }
        }
    } else if (header[2]==10) {
        int total=width*height;
        int x=0, done=0;
        unsigned char* row; int step;
        if (top!=0) { step=pitch; row=data; } else { int last=height-1; step=-pitch; row=data+last*pitch; }
        while (done<total) {
            char packet=FileReadByte(&file);
            if (packet&128) {
                int n=(packet&127)+1;
                done+=n;
                file.Read(pixel,bpp);
                for (int i=0; i<n; ++i) {
                    for (int k=0; k<bpp; ++k) {
                        row[x++]=pixel[k];
                        if (x>=pitch) { x=0; row+=step; }
                    }
                }
            } else {
                int n=(packet&127)+1;
                done+=n;
                n*=bpp;
                for (int i=0; i<n; ++i) {
                    row[x++]=FileReadByte(&file);
                    if (x>=pitch) { x=0; row+=step; }
                }
            }
        }
    } else { file.Close(); return 0; }
    file.Close();
    return 1;
}

// FUNCTION: RALLYTROPHY 0x4ac730
// SYMBOL: ?Save@VidImage@@QAEHPBD@Z
// 2026-12-15 (iteration 245): VidImage::Save (the fastcall SaveImageTga with its unused edx was this thiscall member; RaceSession saves the
// F12 screenshot through it). Old text:
#if 0
int __fastcall SaveImageTga(ImgW5* img, int, const char* name)
{
    unsigned char h[18];
    h[0]=28; h[1]=0; h[2]=2;
    h[3]=0; h[4]=0; h[5]=0; h[6]=0; h[7]=0;
    h[8]=0; h[9]=0; h[10]=0; h[11]=0;
    h[12]=(unsigned char)img->width; h[13]=(unsigned char)(img->width>>8);
    h[14]=(unsigned char)img->height; h[15]=(unsigned char)(img->height>>8);
    h[17]=32;
    if (img->format<5) {
        const int& height = img->height;
        ((ImageOps*)img)->Convert(3);
        h[16]=24;
        File f;
        if ((char)f.Open(name,0x82)) {
            f.Write(h,18);
            f.Write("Bugbear Entertainment Ltd. \0",h[0]);
            int n = height * img->width;
            f.Write(img->pixels,n*3);
            f.Close();
        }
    } else {
        ((ImageOps*)img)->Convert(7);
        h[16]=32;
        File f;
        if ((char)f.Open(name,0x82)) {
            f.Write(h,18);
            f.Write("Bugbear Entertainment Ltd. \0",h[0]);
            const int& height = img->height;
            int n = height * img->width;
            f.Write(img->pixels,n*4);
            f.Close();
        }
    }
    return 1;
}
#endif
int VidImage::Save(const char* name)
{
    unsigned char h[18];
    h[0]=28; h[1]=0; h[2]=2;
    h[3]=0; h[4]=0; h[5]=0; h[6]=0; h[7]=0;
    h[8]=0; h[9]=0; h[10]=0; h[11]=0;
    h[12]=(unsigned char)width; h[13]=(unsigned char)(width>>8);
    h[14]=(unsigned char)height; h[15]=(unsigned char)(height>>8);
    h[17]=32;
    if (format<5) {
        const int& h2 = height;
        Convert(3);
        h[16]=24;
        File f;
        if ((char)f.Open(name,0x82)) {
            f.Write(h,18);
            f.Write("Bugbear Entertainment Ltd. \0",h[0]);
            int n = h2 * width;
            f.Write(data,n*3);
            f.Close();
        }
    } else {
        Convert(7);
        h[16]=32;
        File f;
        if ((char)f.Open(name,0x82)) {
            f.Write(h,18);
            f.Write("Bugbear Entertainment Ltd. \0",h[0]);
            const int& h2 = height;
            int n = h2 * width;
            f.Write(data,n*4);
            f.Close();
        }
    }
    return 1;
}

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}
static __forceinline void ClampChannel(float& v)
{
    if (*(int*)&v<0) v=0.0f;
    else if (*(int*)&v>0x437f0000) v=255.0f;
}
static const float fixed16ToFloat = 0.0000152587890625f; // 1 / 65536: fraction of a 16.16 source coordinate
static const float roundingBias = 0.5f;                  // added to each blended channel
// FUNCTION: RALLYTROPHY 0x4ac920
// 2026-12-22 (iteration 305): EXACT (1080). The original keeps the four fistp results at 2 references, below the PxQ copies; that needs a named float
// constant in the function (rule from NOTES iteration 302, not traced here: without one each asm operand counts 3 references). With 1/65536 and 0.5 named
// the slots, the y-loop head and the size agree; 1.0f stays a literal (naming it too: 1088 or more). Previous lines: commit 43e1adac.
// History: analysis/history/unk_4aaca0.md
void BitmapOps::Resize(unsigned int newWidth, unsigned int newHeight, unsigned int outputFormat)
{
    struct PxQ { unsigned char b,g,r,a; };
    if (newWidth==(unsigned int)width && newHeight==(unsigned int)height) return;
    unsigned int oldFormat=format;
    unsigned int* src;
    if (bpp!=4) {
        src=DecodeArgb32(this);
        delete[] data; delete[] palette;
    } else src=(unsigned int*)data;
    format=7;
    data=new unsigned char[newWidth*newHeight*4]; palette=0;
    unsigned int* dst=(unsigned int*)data;
    for (unsigned int y=0; y<newHeight; ++y) {
        unsigned int fy=((y<<16)/(newHeight-1))*((unsigned int)height-1);
        unsigned int iy=fy>>16;
        unsigned int* a=src+width*iy;
        unsigned int* b;
        if (iy>=(unsigned int)height-1) b=a; else b=a+width;
        float ty=(float)(fy&65535)*fixed16ToFloat;
        float sy=1.0f-ty;
        for (unsigned int x=0; x<newWidth; ++x) {
            float hi0=255.0f,lo0=0.0f,hi1=255.0f,lo1=0.0f,hi2=255.0f,lo2=0.0f,hi3=255.0f,lo3=0.0f;
            unsigned int fx=((x<<16)/(newWidth-1))*((unsigned int)width-1);
            unsigned int ix=fx>>16;
            unsigned int one=1; if (ix>=(unsigned int)width-1) one=0; unsigned int j4=(ix+one)<<2;
            PxQ c0=((PxQ*)a)[ix], c1=*(PxQ*)((char*)a+j4), c2=((PxQ*)b)[ix], c3=*(PxQ*)((char*)b+j4);
            float tx=(float)(fx&65535)*fixed16ToFloat;
            float w0=(1.0f-tx)*sy, w1=tx*sy, w2=(1.0f-tx)*ty, w3=tx*ty;
            float blue=(float)c3.b*w3+(float)c2.b*w2+(float)c1.b*w1+(float)c0.b*w0+roundingBias;
            float green=(float)c3.g*w3+(float)c2.g*w2+(float)c1.g*w1+(float)c0.g*w0+roundingBias;
            float red=(float)c3.r*w3+(float)c2.r*w2+(float)c1.r*w1+(float)c0.r*w0+roundingBias;
            float alpha=(float)c0.a*w0+(float)c2.a*w2+(float)c1.a*w1+(float)c3.a*w3+roundingBias;
            if (*(int*)&blue<*(int*)&lo0) blue=0.0f; else if (*(int*)&blue>*(int*)&hi0) blue=255.0f; if (*(int*)&green<*(int*)&lo1) green=0.0f; else if (*(int*)&green>*(int*)&hi1) green=255.0f; if (*(int*)&red<*(int*)&lo2) red=0.0f; else if (*(int*)&red>*(int*)&hi2) red=255.0f; if (*(int*)&alpha<*(int*)&lo3) alpha=0.0f; else if (*(int*)&alpha>*(int*)&hi3) alpha=255.0f;
            int ib=RoundF(blue), ig=RoundF(green), ir=RoundF(red), ia=RoundF(alpha);
            *dst++=(((ia<<8|ir)<<8|ig)<<8)|ib;
        }
    }
    delete[] src;
    width=newWidth; height=newHeight; pitch=newWidth*4; bits=32; bpp=4;
    if (outputFormat!=0xffffffff) { Convert(outputFormat); return; }
    Convert(oldFormat);
}

struct TX { unsigned char b, g, r, a; };
// FUNCTION: RALLYTROPHY 0x4acd60
// Texel bytes via a plain struct (no Color EH state); output row cursor walks in the for-increment; ConvertImageFormat called through a thiscall twin so no edx is set.
// 2026-12-18 (iteration 269): the decode is DecodeArgb32(this) (was the fun_004ab910 alias; previous text: commit 403cd46). Same bytes.
void BitmapOps::Downsample(int xShift, int yShift, int outputFormat)
{
    int shift = xShift + yShift;
    if (shift != 0) {
        // 2026-12-24 (iteration 340): the width through a reference (was a volatile read). Previous line: commit 2e8ec187.
        const int& columns = width;
        int w = columns >> xShift;
        int h = height >> yShift;
        int pw = 1;
        while (pw < width) pw <<= 1;
        int ph = 1;
        while (ph < height) ph <<= 1;
        if (pw != width || ph != height)
            throw std::runtime_error(std::string("Trying to downsample bitmap which isn't power of 2."));
        int oldFormat = format;
        unsigned* src;
        if (bpp != 4) {
            src = DecodeArgb32(this);
            operator delete(data);
        } else src = (unsigned*)data;
        operator delete(palette);
        format = 7;
        unsigned* dst = (unsigned*)operator new(h * w * 4);
        data = (unsigned char*)dst;
        palette = 0;
        unsigned* cur = dst;
        int y, x;
        int dx = 1 << xShift;
        int dy = 1 << yShift;
        for (y = 0; y < h; cur += w, ++y) {
            int top = y << yShift;
            unsigned* out = cur;
            int bottom = top + dy;
            for (x = 0; x < w; ++x) {
                int left = x << xShift;
                unsigned b = 0, g = 0, r = 0, a = 0;
                int right = left + dx;
                unsigned* row = src + width * top;
                for (int yy = top; yy < bottom; ++yy) {
                    for (int xx = left; xx < right; ++xx) {
                        TX pixel; *(unsigned*)&pixel = row[xx];
                        b += (unsigned)pixel.b;
                        g += (unsigned)pixel.g;
                        r += (unsigned)pixel.r;
                        a += (unsigned)pixel.a;
                    }
                    row += width;
                }
                *out++ = ((((r >> shift) & 255) | ((a >> shift) << 8)) << 8 |
                          ((g >> shift) & 255)) << 8 | ((b >> shift) & 255);
            }
        }
        operator delete(src);
        pitch = w * 4;
        width = w;
        height = h;
        bits = 32;
        bpp = 4;
        if (outputFormat != -1) ((CvtTwin*)this)->Conv(outputFormat);
        else ((CvtTwin*)this)->Conv(oldFormat);
    }
}

// Copies a w x h pixel rectangle from source into this image; does nothing when the formats differ.
// FUNCTION: RALLYTROPHY 0x4ad110
void BitmapOps::Blit(VidImage* source, int x, int y, int sourceX, int sourceY, int w, int h)
{
    if (format != source->format) {
        return;
    }
    int sourcePitch = source->pitch;
    unsigned char* src = source->data + sourceX * source->bpp + sourceY * sourcePitch;
    unsigned char* dst = data + x * bpp + y * pitch;
    int rowBytes = w * bpp;
    for (int row = 0; row < h; row++) {
        memcpy(dst, src, rowBytes);
        dst += pitch;
        src += sourcePitch;
    }
}

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
void VidImage::Base() {}
