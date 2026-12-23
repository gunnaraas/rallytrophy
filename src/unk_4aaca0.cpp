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
extern "C" void __cdecl fun_004bd000(void* p);
extern "C" void* __cdecl fun_004c1276(int bytes);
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
extern float DAT_004e138c;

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


// Image format conversion (0x4ab010): decodes to 32-bit via 0x4ab910, repacks to the requested format.

// 2026-12-18 (iteration 269): DecodeArgb32 is declared once, in include/unk_4ab910.h, on VidImage (was this second extern on the ImgW5 view). Old line:
#if 0
extern unsigned int* __fastcall DecodeArgb32(ImgW5* img, int unused);
#endif
extern void* __cdecl PoolAlloc(unsigned int bytes); // 0x4c1276 (operator new)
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
struct CStr : XStringRep {
    bool Grow(unsigned int n, bool trim);
    void Eos(unsigned int n);
#if 0 // 2026-12-17 (iteration 261): XStringRep base. Old line:
    CStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) {
#endif
    CStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : XStringRep(al) {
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
    ~CStr() { TidyIn(true); }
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
#pragma comment(linker, "/alternatename:?Grow@CStr@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Eos@CStr@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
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
static inline unsigned char* NewPalette() { return (unsigned char*)PoolAlloc(0x300); }
#define ALLOC0(d, T, n) d = (T*)PoolAlloc(n); img->data = (unsigned char*)d; if (!d) throw std::logic_error(*(std::string*)&CStr(outOfMemory))
#define ALLOC(d, T, n) d = (T*)PoolAlloc(n); img->data = (unsigned char*)d; if (!d) throw std::logic_error(*(std::string*)&AStr(outOfMemory))

// 2026-12-14 (iteration 160, TU merge, ~8 compiles): now in the merged TU with the single file-static outOfMemory (the extern PTR_s_Out_of_memory_0050216c is gone): 2282/1241 bytes unchanged, insdiff --norm 335 -> 331 lines.
// NONMATCHING: RALLYTROPHY 0x4ab010
// original: FUN_004ab010
// reason: first draft; inlined throw/string construction and loop scheduling unverified
// Tried 2026-10-31: per-site ALLOC macro (inline logic_error throw; AStr = inline zeroing + out-of-line assign for sites 1-6/fmt10, CStr = out-of-line _Grow/_Eos for the fmt0 site), 8 discarded Bal(1) at function end (inline budget), n computed per branch, PoolFree(src) not advanced s (fixes a behavioural bug), copy pointers dd/s; 572->~380 insns, size 2314 vs 2302. Bit-mask expansions were already right. Still differs: loop pointer/temp registers (original keeps s in ecx, d in edx, v in eax) and prologue eax/ecx choices.
// Tried 2026-11-01 re-pass: ~35 variants (Bal(1) start x end grid saturates, s declared per branch/after ALLOC, src as fmt-slot reference, volatile src/PoolFree(src), s via &src[0]/casts/second local, indexed src loops); none beat baseline 381 insns differ. Original keeps src in ebp only to copy it into s (ecx, d copy in edx) then reuses ebp as a temp and reloads src from its slot; VC6 coalesces s with src (s=ebp) in every form tried.
// Tried 2026-11-13 pass (Sonnet): 381 -> 200 insns differ (2314 -> 2320 bytes, 1622 -> 1476 differing): fmt3 copy loop as three *dd++ = *sb++ plus sb++ with a separate unsigned char* sb (s copy now in ecx like the original); AStr takes char* const& (global read lazily, byte copy before the load); explicit fmt==7 branch before fmt==10 (VC6 tail-merges the bpp/pixels stores); fmt10 test via local v; fmt0 loop via sp copy and v temp, palette stores in order 0,1,2; fmt1 sp copy before ALLOC. Rejected: inline Pk helpers for loops (all arg orders), sp copies in fmt2/5/6, sp after ALLOC (src reloaded from slot, n in ebp), for-init copies. Remaining: original keeps src in ebp until the per-branch copy (mov ecx,ebp) then reuses ebp as loop temp; register choice (al/cl, eax/ecx) in the 8 throw blocks; fmt1 site 3 bytes longer.
// Tried 2026-11-16 pass (r31): sibling FUN_004ab910 levers do not transfer: '++s' in the for-step (all 63 subsets of the 6 loops) leaves 200 insns, fmt0/fmt10 loops give 2316 bytes but 231 insns; b,g,r(,a) channel locals (15 subsets) change nothing; fmt1 without sp / sp after n / sp assigned after ALLOC no gain (202-204). Still 200 insns, 2320 bytes.
// Tried 2026-12-06 (rung 10, Sonnet): 1476 -> 1317 differing bytes (2320 -> 2318 bytes). No top-level `s` alias: each loop branch copies `unsigned int* sp = src;` (fmt3: `sb = (unsigned char*)src`) AFTER ALLOC/dd, fmt10 declares its own `s` at the branch; with the copy after the alloc call the original's `mov ecx,ebp` shape and n in edi appear in fmt1/2/5/6/0 (loops now agree with the original except register names). Still differs: VC6 assigns src to ebx and the zero constant to ebp (original: src ebp, zero ebx) as soon as fmt1's copy follows its ALLOC (any form: sp from s/src, for-init, index, cast); the 2nd PoolFree arg and const 1 pick ecx/edx (orig eax/ecx); fmt10 stores `d[x>>3]` as a split load/or/store (orig) vs one `or [mem],reg` (all RMW spellings, BYTE& helper, pointer forms identical). Per-branch subsets of the transform give src=ebp but misplace fmt1 (n in ebp, src reloaded from its slot) or other branches (src in edi): allocation is global and fragile. Prior: fmt1 `*s++` without a copy gives n=edi, src=ebp but the loop walks ebp (385 insns).
// Tried 2026-12-08 (j4, ~45 compiles): size gap 16 -> 15 only. Original keeps src in memory (reloads [esp+0x80] for PoolFree in every branch, ebx/ebp free as loop temps, n stays in edi; ours keeps src in a register and spills n in loops); `unsigned int* volatile* pv = &src; PoolFree(*pv)` reproduces that (2301 bytes, 1230 differing, steering, NOT kept) but src/zero land in ebx/ebp swapped, so it never gets exact. struct/array/ref holders for src are scalarized by VC6 (no change). fmt10: reloading d from img->pixels, `d[x>>3] = d[x>>3] | b`, local b/o temps, img->pixels as row: no effect or +61 bytes. Shared function-level `int n` 1317 -> 1313 (kept). Extra zero stores / chained zero / ordering: no gain.
// 2026-12-08 steering cleanup (merge): the discarded Bal() inline-budget ballast calls removed (dummy statements in a non-exact function, LOOP.md rule; same ruling as 2026-12-06): 2317/1313 -> 2469/1750 (built/differing). The ballast stood in for inline expansions the original spends here and we lack (NOTES 'VC6 inline budget': spent from the end backwards); finding those real inline sites (hand-expanded STL, inline accessors/ctors) is the lead, and the ballast count is the measure of how many are missing.
// 2026-12-08 iteration 85 (~25 compiles): the ballast's real counterparts are inline helpers after the last throw site: RowBytes() for the stride (also fmt10's rowBytes), SetFormat() for the format/bytesPerPixel/bpp triple in every branch, SetGrey() per palette entry, Green() for the grey level, NewPalette() for the 0x300 palette: 2469/1750 -> 2317/1313 (the ballast state), all eight copies now call _Tidy+assign like the original. Probes: 1-5 discarded inline calls after site 7 step the size down, 6+ saturate at 2317; before site 7 they barely help; real std::string ctors instead of AStr/CStr give 2393 with an irregular per-site pattern. Not counted (no change): a value-returning Green() in a temp form, a SetGreyPalette() wrapper (nested helpers add nothing), PixelCount(), a CStr::Tidy() member, AllocGrey() inline function for site 7 (2297/1304 but site 7's copy becomes a copy-ctor call: wrong shape). Left: global register choice (src ebx/ebp swap, n spill), see the notes above.
// 2026-12-09 rung 2 (~65 compiles): fmt 5/6 store `img->format = fmt` BEFORE n = h*w (the original stores edi before edi is reused for n; our SetFormat stored the immediate after): 2317/1313 -> 2309/1245, insdiff --norm 345 -> 341. Not the swap: src/zero still ebx/ebp swapped. A probe `img->stride = 0` after fmt1's PoolFree (zero live past the loop) does swap them (zero ebx, src ebp, insdiff 261, 2299) but is not a real original statement; no natural source of an extra zero use found. No effect: format via fmt for every branch, int fmt, const img, const src, n/src declaration order, FreeBuffers() inline helper (plain/forceinline/partial), expression order in fmt6 loop, pre/post-dec, while/for loop shapes, byte-pointer src, chained zero stores, old-pointer temps before PoolFree (271 insns but 2314 bytes).
// 2026-12-09 iteration 117, rung 2b (~48 compiles): fmt0 loop as `for (; n > 0; n--, sp++) *dd++ = Green(*sp);` (read pointer advanced in the for-step) removes the n spill/reload in that loop (loop body now equals the original): 2309/1245 -> 2284/1243 (built/differing), insdiff --norm 341 -> 340. The same step form in fmt1/2/5/6 (all four, or each alone) is worse (358-494 insns); fmt3 with `sb++` in the step is equal. No effect: fmt10 RMW spellings (cast, local byte, int-width, pointer q) give the split load/or/store but +5 bytes and src/zero stay swapped (the original d sits in edx, ours ebp), unsigned/zero-init n, interleaved zero stores, null checks, extra stride store, `n != 0`. Dropping the `h` local in fmt10 (img->height at both uses) gives 318 insns but 2277 bytes/1254 differing and a re-ordered block layout (not kept). Left: src/zero ebx/ebp swap, fmt10 split RMW.
// 2026-12-14 (iteration 146, rung 3b, ~33 compiles): fmt10 declares rowBytes before h (natural): 2284/1243 -> 2282/1241 built/differing, insdiff --norm 340 -> 335. Not kept (steering or worse bytes): separate `row` pointer for the fmt10 loop (`unsigned char* row = d`) fixes the src/zero ebx/ebp swap and gives 310 insns but spills n in the fmt1/2 loops and the size jumps to 2359/1694; h declared after SetFormat gives 318 insns but 2277/1254. No effect: step-advance of d, x<w local, x%8, x/8, index-based s[x]+row advance, for-up y loop, unsigned rowBytes, total local, RMW spellings, SetFormat/n order in fmt0/1/2/3. Left: src/zero swap and n spill (src kept in memory by the original), fmt10 split RMW.
// 2026-12-14 (iteration 153, rung 3b, ~35 compiles): no gain, still 2282/1241 built/differing, insdiff --norm 335. Worse or equal: fmt10 `s = src` copied before ALLOC (insdiff 284 but 2355 bytes, branch layout moves), `row = img->pixels` pointer for the bit loop (305 insns, 2357 bytes), `d = img->pixels` reload (2287/1254), `v = *s; s++` / `*s` with step-advance / bit local before the load (2287/1254 or worse), `(int)v < 0`, y loop from h or `y-- > 0`, rowBytes before h, pixels/palette zero stores swapped (1243), step-advance or while forms for all four n loops (1267-1595). Left: src/zero ebx/ebp swap, d in edx (original) vs ebp, fmt10 split RMW.
// 2026-12-14 (iteration 162, rung 3b, ~22 compiles): FUN_004ab910's levers do not transfer; no gain, still 2282/1241, insdiff --norm 331. Indexed `src[x]` reads with an `x < n` loop in fmt1 (2287/1261, 409 lines), fmt2 (2287/1261, 345), fmt6 (2287/1258, 345), fmt0 (unchanged); fmt3 `sb[0..2]` + `sb += 4` (original walks inc/inc/add 2, so it loses the loop shape). fmt10: `d[x>>3] = d[x>>3] | bit` in four spellings gives the split load/or/store and 2287 bytes (gap 20 -> 15) but 1254 differing/343 lines; with h dropped 2282/1261/326; `row = img->pixels` for the bit loop moves the inline-budget boundary (+312/-293 bytes, 2352). Left: src/zero ebx/ebp swap (zero ranks below src; original shows no natural extra zero use), fmt10 reload of img->height/pixels after the memset.
// 2026-12-17 (iteration 260, ~12 compiles): still 2282/1241, insdiff --norm 331. EH map (ehmap 0x4ab010): 7 throw sites, each a string temp (even state, ebp-0x54 / -0x64 for the fmt0 site) and the logic_error (odd state); the brief's state-sequence difference (orig 1,0,3,2,5,7,6,... ours 1,3,2,5,4,...) is the zero register, not the unwind order (same unwind map): the original stores the first site's state 0 from ebx (dword) and bl (byte reset); ours has zero in ebp (no byte form: immediate 0), and at the fmt3/fmt6/fmt0 sites ours loads the state constant into the then-free ebx (`mov ebx,4; mov [esp+0x7c],ebx`, also 8 and 12), which a state-store parse does not see. Kept: AStr/CStr destructors are std::string's (BEHAVIOUR FIX, see the structs; the out-of-line copy is byte-identical to 0x430720; ehcheck --nonmatching state-12 funclet finding gone; bytes unchanged). Measured: destructors declared out of line and aliased to the basic_string dtor (as VidString) 2287/1254 and the exception objects' slots move (states 9/11 vs 13 swapped): an empty inline dtor counts in the inline budget; AStr ctor as xstring's `_Tidy(), assign(s)` with an inline _Tidy body: not expanded (out-of-line call with `push 0`): src/zero swap FIXED (ebp = src, ebx = zero) but 2289/1597 (a real call the original does not have); the same with __forceinline _Tidy 2287/1254, swap back; `ptr = 0, len = 0, res = 0` comma form, assign through char_traits::length or a nested AssignS, char_traits::copy in CStr: identical; fmt10 `row = img->pixels` after the memset (the original reloads pixels and height there) 2355/1688 (inline-budget boundary moves, as iterations 153/162). Lead: the src/zero ranking reacts to one extra real zero use before the first throw site's string ctor; the original's must come from an inline expansion that emits no code.
// 2026-12-17 (iteration 262, ~60 compiles): no change kept, still 2282/1241, raw insdiff 415 lines. Real `std::string(outOfMemory)` messages (the ReadBatch lever, iteration 261): all seven sites 2482/1816, sites 1-6 only 2516/1844, site 1 only 2317/1665, fmt0 only 2241/1270; the src/zero ebx/ebp swap stays in every form. Site shapes (calls.py): the original builds sites 1-6 as inline _Tidy (three zero stores) + out-of-line assign(s,n) and fmt0 as inline _Tidy + inline assign (_Grow/_Eos calls); a real std::string site here compiles to the reverse (_Tidy CALL + inline assign) whenever more than one site is real, and 4 or 10 trailing discarded inline calls (probe) do not move it, so the AStr/CStr stand-ins stay (a single real site at fmt0 gives inline _Tidy + assign call, still not the original's full expansion). No reaction to symbol count: 1-20 file-scope typedefs before the function and 1-9 block-scope typedefs at its top all 1241 (not the mod-64 tie of LoadConfig). fmt6's OR terms come out (>>12,>>8,>>4,>>16) whatever the source order (4 orders, identical), fmt5's likewise (6 orders identical): the order is VC6's own, not the source's. Measured, not kept: the function as the real member `void VidImage::Convert(int fmt)` (declared in include/unk_4aaca0.h at 0x4ab010; thiscall, no dummy edx, fun_004ab910(this), this->data/pitch/bits/bpp, CvtTwin aliased to ?Convert@VidImage@@QAEXH@Z): same registers (swap stays), only fmt5's OR order flips, 1243 (+2): a quality lead (retires the VidImage::Convert phantom row) once the fmt5 tie is understood. `for (int i = 0; i < n; i++)` count loop in fmt1 and `int fmt`: identical.
// 2026-12-18 (iteration 267, 1 compile): the DecodeArgb32 lever (per-case locals) does not carry here: `int n` declared in each format branch instead of
// once at function scope gives identical bytes (2282 / 1241). Not kept.
// 2026-12-18 (iteration 269, 1 compile): takes the VidImage (was the ImgW5 view: stride / bpp / bytesPerPixel / pixels are pitch / bits / bpp / data) and calls
// DecodeArgb32(img) with its one parameter (was DecodeArgb32(img, edx)); previous text: commit 403cd46. Same 2282 / 1241. The edx parameter stays: this is
// VidImage::Convert under the fastcall form (the member form was measured at +2 in iteration 262).
void __fastcall ConvertImageFormat(VidImage* img, int edx, unsigned int fmt)
{
    if (fmt == (unsigned int)img->format) return;
    unsigned int* src = DecodeArgb32(img);
#if 0 // 2026-12-18 (iteration 269): VidImage member name. Old line:
    PoolFree(img->pixels); // guess: extraout_ECX args; likely the old pixel/palette buffers
#endif
    PoolFree(img->data); // guess: extraout_ECX args; likely the old pixel/palette buffers
    PoolFree(img->palette);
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
        PoolFree(src);
    } else if (fmt == 2) {
        n = img->height * img->width;
        SetFormat(img, 2, 2, 16);
        unsigned short* d; ALLOC(d, unsigned short, n * 2);
        unsigned short* dd = d; unsigned int* sp = src;
        for (; n > 0; n--) {
            unsigned int v = *sp++;
            *dd++ = (unsigned short)((v >> 8) & 0xf800 | (v >> 5) & 0x7e0 | (v >> 3) & 0x1f);
        }
        PoolFree(src);
    } else if (fmt == 3) {
        n = img->height * img->width;
        SetFormat(img, 3, 3, 24);
        unsigned char* d; ALLOC(d, unsigned char, n * 3);
        unsigned char* dd = d; unsigned char* sb = (unsigned char*)src;
        for (; n > 0; n--) { *dd++ = *sb++; *dd++ = *sb++; *dd++ = *sb++; sb++; }
        PoolFree(src);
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
        PoolFree(src);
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
        PoolFree(src);
    } else if (fmt == 7) {
        SetFormat(img, 7, 4, 32);
        img->data = (unsigned char*)src;
    } else if (fmt == 10) {
        int rowBytes = RowBytes(1, img->width);
        int h = img->height;
        SetFormat(img, 10, 1, 1);
        unsigned char* d; ALLOC(d, unsigned char, h * rowBytes);
        memset(d, 0, h * rowBytes);
        unsigned int* s = src;
        for (int y = img->height; y > 0; y--) {
            for (int x = 0; x < img->width; x++) {
                unsigned int v = *s++;
                if (v & 0x80000000)
                    d[x >> 3] |= (unsigned char)(1 << (x & 7));
            }
            d += rowBytes;
        }
        PoolFree(src);
    } else if (fmt == 0) {
        n = img->height * img->width;
        SetFormat(img, 0, 1, 8);
        unsigned char* d; ALLOC0(d, unsigned char, n);
        unsigned char* dd = d; unsigned int* sp = src;
        for (; n > 0; n--, sp++) *dd++ = Green(*sp);
        unsigned char* p = NewPalette();
        img->palette = p;
        for (int i = 0; i < 256; i++, p += 3) SetGrey(p, i);
        PoolFree(src);
    } else {
        SetFormat(img, 4, 4, 32);
        img->data = (unsigned char*)src;
    }
    img->pitch = RowBytes(img->bits, img->width);
}


extern void* __cdecl PoolAlloc(unsigned int);
extern void __cdecl PoolFree(void*);
extern char __fastcall FileReadByte(void* file); // 0x4a5ec0 (src/file.cpp)
// 2026-12-14 (iteration 160, TU merge, ~8 compiles): merged TU + file-static outOfMemory (the earlier rejection is void: one TU, one static): 1556 bytes, 53 -> 51 differing, insdiff --norm 8 -> 4 lines; the edi/esi string-pointer swap is fixed, only the two epilogue reload orders are left.
// NONMATCHING: RALLYTROPHY 0x4ab910
// MSVC6 exception temporary layout and per-format loop register allocation differ.
// Tried 2026-10-31: 6 discarded Bal(1) calls at start restore the out-of-line std::string _Eos/inline budget (348->199 with palette index form + exact 565/5551/4444 expressions from the asm); volatile zero `z` for the null test, h loaded before w: 175. Still differs: original keeps 0 in ebp (cmp esi,ebp in h guards, xor ebp,ebp after the call, not before) and `mov [esp+0x18],edi` spills sit after the alloc args; per-case row/h spill registers differ.
// Tried 2026-11-01 re-pass: 21 variants (z read-zero after alloc, h>z/x>z guards, volatile w/h loads, w-before-h, n=w*h*4 local, result split decl, fm local, named string temp, Bal moves): all 175-198 vs base 175; the compiler ignores z in guards and the ebp-zero / post-alloc spill order never moved.
// Tried 2026-11-01 Bal sweep: start 0-12 (0/1 worse 182/183, 2-12 all 175 at 1540 bytes), end 0-12 on start 0/2/6 (1 gives 225 at 1532, 2+ shrink to 1304/1264 and 250+ differ): no gain, still 175.
// 2026-11-16 pass: 175 -> 128 insns differ, code+jump table now 1556 = original (was 1540): case 5 '++s' in the for-increment, g/r split (g=,r=,g|=,a=,r|=), case 6 and case 1/2 declarations in b,g,r(,a) order; ~120 variants (z forms, or-order permutations, s++ tail in case 6) rejected. Left: volatile z prologue stores (orig keeps img/0 in edi/ebp across the whole function), case 3 row in eax vs ebp (ebp is the zero in the original), cmp/test h guards in cases 2/3.
// 2026-12-06 rung 10 (Sonnet, ~85 compiles): the volatile `z` is what costs the prologue: without it the pre-call spills of img/w match the original (893 -> 1221 raw bytes only because everything shifts; normalised line diff 158 -> 171) and the only first-divergence left is `xor ebp,ebp` + `cmp eax,ebp` after PoolAlloc (we emit `test eax,eax`, zero reg appears later in the throw block, so h guards stay `test`). Per NOTES 'Zero-constant register' the zero is hoisted to the dominator of its uses: the original needs a zero use in the main path. Not it (all identical to plain, folded): `T* result=0` / `row=0` / `d=0` before the alloc, `int zero=0` (+ (void)&zero, Bal(zero), &zero pointer), `!result`, `0==result`, `new unsigned[w*h]`, string named temp, unsigned h/w, y-counted/function-scope x loops, `i=0` reused as x counter; non-volatile `*(int*)&z=0`; volatile z placed after the loads or after the alloc (158/196).
// 2026-12-08 (steering cleanup): removed volatile z (null test is now `!result`). Steering bought: 893 differing bytes at 1556 -> 1221 at 1552 plain (see 2026-12-06 note). Retried zero-use forms (result=0 then assign, `== 0`, unused/used int n/y/i=0): all 1221, folded.
// 2026-12-08 steering cleanup (merge): the six discarded Bal(1) calls removed (steering in a non-exact function): 1552/1221 -> 1548/1304 differing. They stood in for inline expansions the original has and we lack (inline budget); finding those real inline sites is the lead.
// 2026-12-08 iteration 85 (~12 compiles): 2 discarded inline calls anywhere before the throw give 1552/1221 (1 does nothing, 3-6 the same as 2): the copy's _Eos is the only expansion short. No real site found before the throw: Ident()/accessor-style h/w loads (initialiser or assignment), an ArgbBytes(w,h) size helper, a NewArgb(count) alloc helper (with or without a probe) are not counted; an AllocOrThrow() inline helper wrapping the alloc+throw collapses the strings (1152/1417); the ConvertImageFormat TU content prepended to this file changes nothing (no TU-context effect).
// 2026-12-09 iteration 103 (~60 compiles, no change, insdiff --norm 155): the zero register EXISTS only with >=1 more zero store in the first throw than ours (1-8 volatile zero stores there flip the null test and all 8 h guards to `cmp esi,zero`, but the zero lands in ecx and splits in the throw block; the original keeps it in ebp across the whole string ctor); Bal(1) x2 inlines _Eos (143 lines) without making the zero exist. Not it: result/void* split, `if (result)` wrapper with the throw after (708), row hoisted to function scope (280, 1504 bytes), named string / logic_error(const char*) / named exception / assign() forms (155-216), std::string(P, strlen(P)) or char_traits::length (puts the zero in ebp and gives the cmp guards, but orders the scas before the Tidy stores and w guards also turn cmp: 189-199 lines). Left: the missing zero use inside the throw and what keeps the zero range alive past `or ecx,-1`.
// 2026-12-09 iteration 122, rung 3b (~38 compiles, no change kept, 1548/1304/155): the zero register is hoisted to the dominator block and placed before its first use in it, so its register depends on whether that use is before the PoolAlloc call: a volatile zero store BEFORE the call (any form) puts the zero live across the call in ebp and makes the whole first throw identical to the original (xor eax,eax, [38]/[3c]=ebp, [34]=edx, cmp eax,ebp, all h guards cmp); with Bal(1) x2 for the inline _Eos that is 130 lines (steering, 1556 bytes). Zero stores AFTER the call (in the throw, or `vz` after the alloc) put the zero in ecx right after the call (cmp eax,ecx; 164-195). The original therefore has a zero use before the call in the entry block that emits no code; `T* r=0; r=alloc`, `top=0` offset, `+base` (0) size/index terms (the last inlines _Eos like Bal x2: 143) are folded and do not make it exist. Hand-written CStr/AStr string temps (as 0x4ab010, 3 plain zero stores) also create the ebp zero at the top (147/177 lines, 1448/1392 bytes) but are puns and change the throw. Not kept; lead: find a natural pre-call zero use.
// 2026-12-14 (iteration 147, rung 3b, ~32 compiles): natural gains 155 -> 145 insdiff --norm lines (size 1548 / 1304 unchanged; the built size counts the 32-byte jump table + nop, real code is 8 bytes short of the original): cases 1/2 advance `++s` in the for-increment like case 5 (-4), case 5 declares g before `b|=b>>5` (-6). Rejected: y=0 / y-counted loop, w before h, h*w / <<2 size, `0<h`, `== (T*)0`, `int z=0` use, ++s placement variants in case 1. Left: the zero register still absent (all `cmp esi,ebp` guards, case 3/4 row in ebp vs eax, edi/esi string-pointer swap) and the inline _Eos at the last copy.
// 2026-12-14 (iteration 159, rung 3b, ~38 compiles): PoolAlloc(img->width*img->height*4) read straight from the members before the h/w locals (loads width then height as the original; 145 -> 131 lines), case 4/7 copy loops and case 2/6 index the source `s[x]` with `x<w` instead of walking `++s` (case 2 alone: 131 -> 10 lines, the zero-in-ebp/test-vs-cmp hunks vanish; case 6 -> 8; cases 1/5 indexed change nothing so they stay walking), size now 1556 = original (the earlier 1523 was a stale figure, jump table included now), 1304 -> 53 differing bytes, insdiff 145 -> 8 lines. Left: edi/esi swap of the Out-of-memory string pointer in the throw (only the file-static outOfMemory fixes it, rejected) and two epilogue reload orders (ebx,edi,ebp vs ebx,ebp,edi; eax,edi,ebx vs eax,ebx,edi). Not it: msg local / (const char*) cast, row declaration order, row+=stride before --h, row declared in the for-init (C2360 except the last case).
// 2026-12-14 merge review: kept (natural: indexed s[x] reads, PoolAlloc reading img->width*img->height like the original). The original is 1524 bytes of code plus a 32-byte switch table at 0x4abf04 (functions.csv's 1523 omits the table); now 1556 = 1556, 1304 -> 53 differing.
// 2026-12-18 (iteration 267): renamed FUN_004ab910 -> DecodeArgb32: returns a new 32-bit ARGB copy of the pixels for every source format (0 palette, 1 x555,
// 2 565, 3 24-bit, 4 x888, 5 1555, 6 4444, 7 8888); VidImage::Copy (convert), ConvertImageFormat, ResizeBilinear and BitmapOps::Downsample use it.
// Callers outside this file: none by this name (fun_004ab910 is the VidImage* view used by Copy/Downsample); include/unk_4ab910.h still declares FUN_004ab910 (lead for the header owner).
// 2026-12-18 (iteration 267, ~50 compiles): each case declares its own `unsigned char* row = img->pixels;` in a case block (was one function-scope `row`; previous body: commit de55727):
// 51 -> 37 differing (1556 / 1556), raw insdiff 212 -> ~45 lines. The original's row slot differs per case ([0x18] shared with w's spill in case 0, [0x20], [0x24], ...)
// and img/w spill at [0x14]/[0x18]: per-case webs, i.e. per-case variables; a function-scope row got one slot [0x14] in every case and pushed img/w up by 4.
// Same 37: row in the for-init, cases 0-5 blocked with 6-7 on a function-scope row (6/7 only blocked: 45), per-case `y` counters (y=h..1 or 0..h-1),
// x loops of cases 1/5 indexed, `s` declared at case scope, h/w declaration order or position (also after the throw), 1-8 block typedefs (no count tie).
// Left: case 6's pack schedules (a&f000000f | g&ff000) | r&ff00000 where the original has (r | a) | g (registers right; the baseline had it right, so the
// case blocks before it flip a scheduler tie), and two row-end reload orders (case 1: original img, w, row; case 5: row, w, img; ours always w last).
// Measured, not kept: case 6 declared b, r, g, a gives 31 (other registers, coincidental alignment); the other 22 orders 36-64; case 1 b/g/r orders 39-66;
// case 6 walking `++s` 47; `*s++` in cases 1/5 129.
// 2026-12-18 (iteration 268): include/unk_4ab910.h declares it as DecodeArgb32 now (the FUN_004ab910 line is retired there).
// 2026-12-18 (iteration 268, 4 compiles, nothing kept, 1556 / 37): case 6's pack written (a | r | g | b), (g | r | a | b), (b | g | a | r) and
// with the outer ORs as r | a | g | b: all 37 (VC6 canonicalises the OR chain; the (a | g) | r schedule is a tie, as iteration 267 found).
// 2026-12-18 (iteration 269, 1 compile): defined on VidImage with one parameter (the declaration in include/unk_4ab910.h; was `(ImgW5* img, int)`, with
// stride / pixels for pitch / data; previous text: commit 403cd46); the fun_004ab910 alias is folded in. Same 1556 / 37.
// 2026-12-22 (iteration 290, ~70 compiles, nothing gained, 1556 / 37): case 6 respelled from the asm's folded masks (same bytes, kept).
// Same 37: case 1 for-increment `row+=img->pitch, --h`; case 1 x counted up with s walking; case 1 v/b/g/r as separate declarations;
// case 6 without the v local (s[x] read per channel); case 0 without the pal local; case 6 masks as (x>>4)&mask in two orders.
// Worse: case 6 declared v, a, r, g, b (61); case 0 reading img->palette[row[x]*3+k] in place (1336, 1552 bytes). Unchanged too:
// 1-14 typedef lines right before the definition, 20 typedef / extern lines at the top of the file or before ConvertImageFormat, 20 unused
// locals in ConvertImageFormat, an unused TgaHeader struct or an 8-value format enum before the function, dropping the unused
// DAT_004e138c extern. (15 or more such lines between this comment block and the definition only push the definition out of
// match.py's 15-line marker window, so the function silently drops out of the report: not a match; see NOTES iteration 290.)
// 2026-12-22 (iteration 303, trace-free probes, nothing kept, 37): case 6's OR order is the operand sort on temp numbers. Probes (change behaviour)
// `d[k] = w*(7+2k);` before the switch: 1-4 stores keep (a | g) | r, 5-8 give the original's (r | a) | g in case 6. So the original has more distinct
// expressions before case 6 (probably a number crossing a boundary; not traced). Folded respellings of cases 0-5 add none; inline pack/row helpers
// move the whole frame (243+ diff lines). The other two hunks are edge-reload order (web numbers), untouched.
unsigned int* __fastcall DecodeArgb32(VidImage* img)
{
    unsigned int* result = (unsigned int*)PoolAlloc(img->width*img->height*4);
    int h = img->height;
    int w = img->width;
    if (!result) throw std::logic_error(std::string(outOfMemory));
    unsigned int* d = result;
    switch (img->format) {
    case 0: {
        unsigned char* row=img->data;
        for (; h>0; --h, row+=img->pitch)
            for (int x=0; x<w; ++x) {
                int i=row[x]*3; unsigned char* pal=img->palette;
                *d++=(((pal[i+2]|0xffffff00)<<8)|pal[i+1])<<8|pal[i];
            }
        break;
    }
    case 1: {
        unsigned char* row=img->data;
        for (; h>0; --h, row+=img->pitch) {
            unsigned short* s=(unsigned short*)row;
            for (int x=w; x>0; --x, ++s) {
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
            for (int x=0; x<w; ++x) {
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
            for (int x=w; x>0; --x, s+=3) *d++=(((s[2]|0xffffff00)<<8)|s[1])<<8|s[0];
        }
        break;
    }
    case 4: {
        unsigned char* row=img->data;
        for (; h>0; --h, row+=img->pitch) {
            unsigned int* s=(unsigned int*)row;
            for (int x=0; x<w; ++x) *d++=s[x]|0xff000000;
        }
        break;
    }
    case 5: {
        unsigned char* row=img->data;
        for (; h>0; --h, row+=img->pitch) {
            unsigned short* s=(unsigned short*)row;
            for (int x=w; x>0; --x, ++s) {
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
            for (int x=0; x<w; ++x) {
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
            for (int x=0; x<w; ++x) *d++=s[x];
        }
    }
    }
    return result;
}
// 2026-12-14 (iteration 160, TU merge, ~8 compiles): merged TU + file-static outOfMemory (same static as the rest of the file): 2034 bytes, 478 -> 474 differing, insdiff --norm 110 -> 102 lines; the other leads above are unchanged.
// NONMATCHING: RALLYTROPHY 0x4abf30
// TGA loader exception temporaries, header access widths and RLE loop scheduling differ.
// Tried 2026-10-31: 395->172: switch() for format/palette depth (cmp/je chain, signed count), pixel[8] (moves it with the string temps), bpp stores before width/height, per-branch row/step setup from a (header[17]>>5)&1 flag, ReadByte declared int (no movzx), n computed inside each RLE arm; Bal(1) sweeps (start/mid/end, 1-13) and throw/ctor forms did not change the third throw. Still differs: stack slots of the exception temps (orig pixel above them), third throw's std::string ctor/copy inlined in the original only, flag/type register swap (cl/dl).
// Tried 2026-11-01 re-pass: 6 discarded Bal(1) at function start (the sweep that matters; 3-5 give 136, 2 none) 172->114; ~35 variants: pixel/header decl order and scope (no effect or worse), inline_depth 0-255, named string/throw forms for the pixel-alloc throw; still differs: exception-temp slot (orig 0x30, ours 0x28, pixel swapped with it), esi/edi in the string copy, one string tail inlined (store) where ours calls out of line, cl/dl flag swap.
// 2026-11-16 pass: pixel[8] -> pixel[5] (any size 3-5 puts the exception temps below it, as in the original; texel reads are at most 4 bytes), row/step setup reads img->stride per branch (no hoist) 114 -> 86 insns, 2023 -> 2030 bytes; ~60 variants rejected: Bal grids, top/type declaration forms (int/uint/short top cost movzx/xor), pixel/header order, HStr twin for site-1 temp (worse), msg local (306 insns). Left: logic_error copy _Eos stays out of line at the last throw (inline budget), top/type cl/dl swap, h/w registers follow it.
// 2026-12-06 rung 10: file-static `static const char* outOfMemory` for this function (as VidImage::Create) fixes the edi/esi string-pointer swap at both Out-of-memory throws (587 -> 583; FUN_004ab910 keeps the extern: the static changed its size); Bal(1) x14 (13 is still 583; 14-24 give 525) lets the third logic_error copy inline its _Eos like the original (2030 -> 2032 bytes); `unsigned top` instead of uchar (xor edx,edx + cmp edx,ebx, but the original size and the loop registers) 525 -> 106 differing bytes at 2034. Left: top is edx/type cl in ours, original top cl (uchar, test cl,cl)/type dl; ~50 variants of top/type declaration/placement/use count, switch dispatch, split row/step ifs gave nothing.
// 2026-12-06 merge review: NOT adopted: the file-static outOfMemory (a different data object than PTR_s_Out_of_memory_0050216c, which the rest of this file and the original use) and the 22 Bal(1) calls (steering is only allowed in an exact function). Kept only `unsigned top`: 587 -> 559, 2032 vs 2034 bytes. The 106-byte state (static + 22 Bal + unsigned top) is the lead if the cl/dl top/type swap is ever solved.
// 2026-12-06 rung 2 (size gap): the missing 2 bytes are the third logic_error copy's inlined _Eos (mov ecx,[esp]/mov [esp],ebp/mov byte [ecx+ebp],0 vs push/lea/call out of line); only Bal(1) x22 closes it (2034, 110 differing), no Bal-free form found. ~20 variants on that base: top as uchar/char/schar/bool/&32/ushort/macro (529-580, 2029-2040 bytes; uchar shifts ebx-zero and cmp/test selection globally), local `type` int/uchar/uint at function head or before switch (1424+ worse). Nothing adopted.
// 2026-12-08 steering cleanup (merge): the six discarded Bal(1) calls removed (steering in a non-exact function): 2032/559 -> 1900/829; the size drop (134 bytes) shows the std::string ops go out of line without them, so the original has real inline expansions here that ours lacks (a lead: hand-expanded string helpers, inline accessors).
// 2026-12-08 inline-site hunt (Sonnet, ~55 compiles): the original's third string site is the most expanded one (ctor assign fully inline with max_size/_Xlen, logic_error copy _Grow + inline _Eos); ours is shaped like sites 1-2. Statements BEFORE the first throw raise it: 2 real inline calls (`int m=Mode(Mode(0xa1))`) -> 2030 bytes/740 differing, >=14 -> 2034/110, 3-4 same as 2, 5 drops back; discarded Bal after throw 1 overshoots (2161), trailing ones shrink it (1739); value-used accessors for header reads (Le16, Fld, a TgaHeader struct with 9 getters) all land AFTER the sites and shrink them (1758-1993); unused inline definitions, `std::logic_error(const char*)`, named msg local, PxStr twin with inline _Eos at site 3 (1937 but 920 differing) gave nothing. No natural inline site before throw 1 found.
// 2026-12-08 iteration 85 (~25 compiles): calls.py: at site 3 ours calls _Eos in the string ctor and assign for the logic_error copy; the original inlines both (copy = _Tidy+_Grow calls). Probes: 2 discarded inline calls anywhere before site 3 (start, after the header read, before the palette or the pixel alloc) give 2030/740 with only the two _Eos left out of line; after site 3 they shrink it (1798); 4 -> 2032/817, 8 -> 1993, 14 at the header -> 2161 (overshoot), 14 at the start with the file-static outOfMemory -> 2034/106 (the old ballast state). Real candidates tried before site 3: Le16() header-field helper (x3, not counted), SetEntry() palette helper (byte args 1896/1412, uint args 1984/1441: copy expands but the ctor collapses, palette code changes), SetDepth() bpp/bytesPerPixel/stride helper (1937/1500, same shape), +SetSize() (1904/1459), FormatForDepth() switch helper (1947/1454). The file-static outOfMemory alone: 829 -> 825 (not kept, see 2026-12-06 review). Open.
// 2026-12-13 (iteration 123, rung 3b, ~65 compiles): format from header[16] as an if/else-if chain instead of switch: 2 more string expansions inline (1900 -> 2030 bytes vs 2034, 829 -> 772 differing, insdiff 158 -> 120; only the two logic_error-copy _Eos calls at sites 2/3 stay out of line). The inline budget follows how many tests precede the throws: 3-6 discarded `if (header[16]==1) {}` after the original switch give 2032/559 (88 lines) and 6 give 2034/110 (62 lines; steering, not kept); a hybrid `if (==16) ... else switch` 764/112; the chain emits jne layout where the original has cmp/je x3 + default first (switch layout), so a natural source with more test nodes AND a switch is still the lead. Not it: preset format + switch, ternary, palette switch as if chain (1175), second switch (2055), case 8, local bpp (int/uchar), uchar/char/bool top and typed `type` local with the extra tests (529, top cl/dl swap stays), file-static string pointer (54 lines, different data object).
// 2026-12-14 (iteration 144, rung 3b, ~75 compiles): `unsigned char top` with the if-chain format (cl/dl top/type swap gone, insdiff 120 -> 88 lines, 2030 vs 2034, raw differing 772 -> 864), RLE `total` local dropped and w loaded before h in the 0x9 branch (lever u): 2032 bytes/101 lines alone; dropping total in both RLE branches alone gives 2034 bytes/616 differing/110 lines, but the original keeps total (imul esi,edx stored before the top test) and every form that keeps it in both branches lands 118-125 lines; top as `header[17]&32` / bool / header read in place, done+=n placements, palette test as switch, hoisted top/bpp/width reads, format switch (1900 bytes) all no better. Left: total spill in the RLE branches, the two logic_error-copy _Eos calls (2+2 bytes), 0x4abf30 string temps.
// Merge review 2026-12-14 (iteration 144): NOT merged. The 120 -> 88 line gain needs `total` dropped from the RLE branches (and w/h order differing per branch), but the original computes total (imul, stored before the top test) and differing bytes rose 772 -> 864; `unsigned char top` alone is worse (2028 bytes, 121 lines).
// 2026-12-14 (iteration 154, rung 3b, ~22 compiles): RLE branches load width before height (`int w=..; int h=..; int total=w*h`) and the 0x9 branch drops its `stride` local (reads img->stride like the 0xa branch): 2030 -> 2034 bytes (size gap closed), 772 -> 478 differing, insdiff 122 -> 112 lines. Not it: top as uchar on this base (2032/786, 99 lines), h*w order, x/done order, 0x9 step/row swap (2025), uchar top via ?: or declared early. Left: total spill/top test (test cl,cl vs cmp reg,ebx) and top/type register swap, format chain layout, two _Eos calls.
// 2026-12-18 (iteration 267): renamed FUN_004abf30 -> LoadTga: reads a Targa file (18-byte header, optional colour map for types 1/9 with 16/24/32-bit
// entries, raw types 1/2, RLE types 9/10, bottom-up unless header[17] bit 5), sets width/height/format/bpp and returns 0 for other types. Called by
// VidImage::Init1 0x4aacd0 (the VidImage(const char* fileName) constructor) through the phantom VidImage::Sub4abf30(int); include/unk_4ab910.h still declares
// FUN_004abf30 (lead for the header owner: declare `int VidImage::LoadTga(const char*)` at 0x4abf30 and retire Sub4abf30).
// 2026-12-18 (iteration 267, ~4 compiles): typing only, bytes unchanged (2034 / 474): the real File::Error / File::Skip (RT_FILE_CHUNK_HELPERS at the top of
// this file, as src/unk_4af230.cpp; every function of the file unchanged) and the real `char FileReadByte(void*)` 0x4a5ec0 replace the ImageFileOps view
// (previous text: commit de55727); `char packet` because FileReadByte returns char (packet & 128 and (packet & 127) + 1 are the same for the sign-extended
// value; `int packet = FileReadByte(...)` sign-extends first: 1910 bytes / 853). ImageFileOps is now unused everywhere (3 definite phantom rows to retire).
// 2026-12-18 (iteration 268): a VidImage member (the thiscall Init1 makes: image in ecx, name pushed, edx untouched; the fastcall form passed
// an unused edx), as Save 0x4ac730: img->width/height/stride/bpp/bytesPerPixel/format/pixels/palette are width/height/pitch/bits/bpp/format/
// data/palette (previous text, `int __fastcall LoadTga(ImgW5* img, int, const char* name)`: commit fcea41e).
// 2026-12-22 (iteration 290, ~12 compiles, nothing kept, 2034 / 474): the first hunk is the format dispatch. The original is a switch
// (cmp/je 16, 24, 32, then the default store `format = 0` first and the cases in reverse order); the if / else-if chain computes the
// same (16 -> 1, 24 -> 3, 32 -> 7, else 0), so no behaviour difference hides there: it is the inline-budget stand-in of iteration 123.
// The switch today: 1904 / 818 (site 3's logic_error copy and string ctor go out of line again); switch + 5, 10, 12 or 14 typedef lines
// right before the definition: 1904 / 818; switch + a `first` colour-map-start local: 1903 / 1442. All three throws' relocation targets
// resolve to the original's (insdiff --resolve --hidden: nothing). Every original throw site that inlines more than the others is the
// last one of its function (ConvertImageFormat site 7, LoadTga site 3): a lead on the budget's order, not tested further.
int VidImage::LoadTga(const char* name)
{
    File file(name,0xa1);
    if (file.Error()) throw std::logic_error(std::string("Bitmap not loaded"));
    unsigned char header[18];
    unsigned char pixel[5];   // the original reserves this little; like it, an unvalidated bpp > 40 would overrun it
    file.Read(header,18);
    file.Skip(header[0]);
    int count=header[5]|header[6]<<8;
    if (header[16]==16) format=1; else if (header[16]==24) format=3; else if (header[16]==32) format=7; else format=0;
    if (header[2]==1 || header[2]==9) {
        palette=(unsigned char*)PoolAlloc(0x300);
        if (!palette) throw std::logic_error(std::string(outOfMemory));
        unsigned char* p=palette+(header[3]|header[4]<<8)*3;
        switch (header[7]) {
        case 16:
            for (; count>0; --count, p+=3) {
                file.Read(pixel,2);
                unsigned int v=pixel[0]|pixel[1]<<8;
                p[0]=(unsigned char)(v<<3); p[1]=(v>>2)&0xf8; p[2]=(v>>7)&0xf8;
            }
            break;
        case 24:
            for (; count>0; --count, p+=3) {
                file.Read(pixel,3);
                p[0]=pixel[0]; p[1]=pixel[1]; p[2]=pixel[2];
            }
            break;
        case 32:
            for (; count>0; --count, p+=3) {
                file.Read(pixel,4);
                p[0]=pixel[0]; p[1]=pixel[1]; p[2]=pixel[2];
            }
        }
    }
    width=header[12]|header[13]<<8;
    height=header[15]<<8|header[14];
    bits=header[16]; bpp=(bits+7)>>3;
    pitch=width*bpp;
    data=(unsigned char*)PoolAlloc(bpp*height*width);
    if (!data) throw std::logic_error(std::string(outOfMemory));
    unsigned top=(header[17]>>5)&1;
    if (header[2]==1 || header[2]==2) {
        if (top) file.Read(data,bpp*height*width);
        else {
            unsigned char* row=data+(height-1)*pitch;
            int stride=pitch;
            for (int y=0; y<height; row-=stride, ++y) file.Read(row,stride);
        }
    } else if (header[2]==9) {
        int w=width; int h=height; int total=w*h;
        int x=0, done=0;
        unsigned char* row; int step;
        if (top) { row=data; step=pitch; }
        else { row=data+(h-1)*pitch; step=-pitch; }
        while (done<total) {
            char packet=FileReadByte(&file);
            if (packet&128) {
                int n=(packet&127)+1;
                done+=n;
                unsigned char v=FileReadByte(&file);
                for (; n>0; --n) {
                    row[x++]=v;
                    if (x>=pitch) { x=0; row+=step; }
                }
            } else {
                int n=(packet&127)+1;
                done+=n;
                for (; n>0; --n) {
                    row[x++]=FileReadByte(&file);
                    if (x>=pitch) { x=0; row+=step; }
                }
            }
        }
    } else if (header[2]==10) {
        int w=width; int h=height; int total=w*h;
        int x=0, done=0;
        unsigned char* row; int step;
        if (top) { step=pitch; row=data; }
        else { step=-pitch; row=data+(h-1)*pitch; }
        while (done<total) {
            char packet=FileReadByte(&file);
            if (packet&128) {
                int n=(packet&127)+1;
                done+=n;
                file.Read(pixel,bpp);
                for (; n>0; --n) for (int k=0; k<bpp; ++k) {
                    row[x++]=pixel[k];
                    if (x>=pitch) { x=0; row+=step; }
                }
            } else {
                int n=(packet&127)+1;
                done+=n;
                n*=bpp;
                for (; n>0; --n) {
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
// NONMATCHING: RALLYTROPHY 0x4ac920
// Bilinear arithmetic is complete; x87 temporaries, clamp expansion and register allocation differ.
// Tried 2026-10-30 night: byte-struct texels (PxQ), per-channel hi/lo clamp locals in the x loop, bpp branch flip, b ternary/else forms (260->140); j=ix+(ix<w-1) still sbb/neg vs original mov 1/jb/xor, sum order c3..c0 and stack slots still differ.
// Tried 2026-11-01 re-pass: 4 j=ix+(ix<w-1) forms (if/else, ++, int k; 160-196 worse) and 6 hi/lo clamp-local declaration orders (140-142, no gain); remaining 140 insns are slot allocation of hi/lo/weights, sum order and hoisted y-loop regs, too many for local edits.
// Tried 2026-11-01 Bal sweep: Bal(1) x0-12 at start crossed with end 0,1,2,3,4,6 (77 variants) all identical 140 insns/1074 bytes (no std::string in this function, so no inline budget to move); sum order c3..c0 with 7 hi/lo declaration orders, and 24 weight declaration permutations (151+ worse, 1067 bytes): no gain; original stores w0->-8,w1->-0x14,w2->-0x1c with w3 on the x87 stack and sums terms in w3,w2,w1,w0 order.
// 2026-11-16 pass: sums c3..c0, branch 'one' + byte-offset j4=(ix+one)<<2 for c1/c3, dst via img->pixels (140 -> 4 normalised hunk lines, 1085 vs 1080); left: y-loop head reloads edi=height (orig restores it with mov edi,ecx at the loop tail).
// 2026-11-18: y-loop edi reload unchanged (4 lines, 1085) by: do/while+guard, goto loop, while loop, hh/H copy in cond or body or everywhere, register h, rows countdown, height>y, y++, y declared outside, extra height use; hm=height-1 with y<=hm 54 worse.
// 2026-11-18 round 2 (slot order): 256 variants of 'blue=lo0/hi0' assigned-from-local (extra refs) = identical code (const-folded); 24 hi-perms, 24 lo-perms, 24 c0..c3 declaration orders: raw insdiff never below 216 (c orders worse, up to 410).
// 2026-12-06 rung 10 (Sonnet): first divergence is the y-loop plumbing (ours: back edge targets `mov edi,[ebp+0xc]` and the guard jumps over it; original keeps edi=height through the loop and restores it with `mov edi,ecx` before the back-edge jb) and the frame: in the original the four fistp temps (-0x60,-0x7c,-0x90,-0x74) are interleaved with the hi/lo floats in the low 2-ref group BELOW the four PxQ structs (-0x40..-0x58, stride 8), ours puts the fistp temps (-0x3c..-0x48) ABOVE the structs: raw bytes only match once that order does. Not it: nameless RoundF() operands in the expression, raw __asm fld/fistp in the body, ib..ia declared at function/loop scope or reversed (identical code).
// 2026-12-08 rung 2 (Sonnet), insdiff --norm stays 4 lines (1085): const params, y/x decl placement and step forms, y!=height, fy/a/b commuted or split, hm1/wm1 hoists, local height copy h in fy/alloc/loop/post (all unify to same code), post-loop statement orders (6-20 worse), shared Scale16 forceinline for fy/fx, row helper (69 worse), int y; the y-loop head reload `mov edi,[ebp+0xc]` (orig restores edi=ecx before the back-edge jb) never moved.
// 2026-12-09 rung 3 (Sonnet): slot order is a function of the compare/use order of hi/lo (declaration order, names and clamp spelling change nothing: fixed permutation [3,0,4,1,6,2,7,5] of the use index); 300 random hi/lo declaration orders, RoundF/FloatToInt/RoundTo/raw-asm result forms (r temps stay above the PxQ structs, ib..ia too), by-value Clamp helpers (constants fold, norm 48), Below() helpers, product/fy spellings, permute.py 12 rounds: no gain, insdiff --norm stays 4. Original keeps r at the same rank as hi/lo (below the structs); ours ranks r above.
// 2026-12-09 iteration 116, rung 2b (Sonnet): only the y-loop edi plumbing is left (+5: ours has a back-edge landing pad `jmp; mov edi,[ebp+0xc]`, the original restores edi=ecx at the tail before jb and serves exit and back edge with one copy). New forms, all identical code (4 norm lines, 1085): break-form loop, do/while with guard, y++, x loop as x++/while/!=, hm=height-1 local, dst/px/pre-declared dst forms, y declared at function scope after src, local decl order (y first: +11 worse), post-loop height store first. Count-down y loop 26 worse. Levers (a) volatile and (b) call fence do not apply (no member cached, no inline-result store); (d) budget: no inline helper is out of line here.
// 2026-12-14 (iteration 145, rung 3b, ~40 compiles): still 4 norm lines, 1085 vs 1080. No gain (4 = same, else worse): alloc into dst first (12), height/width store order (6), format store after palette (6), b from src*(iy+1) forms (10/63), dst[y*width+x] (208), const oh/ow locals for img->width/height in the loop (30-176), x/y declared at function scope, wm=width-1 hoist, ptr-add b (20), one Convert call (17), src initialised from pixels (17), oldFormat read late (18), width countdown (89), ty/sy placement (32-39), alloc spelled height*width*4 / <<2 / height*(width*4) (4), cond order (9). Frame hint: original src slot is above y (-0x20 vs -0x24), ours has y above src, same edi-head plumbing remains.
// 2026-12-14 (iteration 151, rung 3b, ~48 compiles): still 4 norm lines, 1085 vs 1080; the iteration-147 sibling pattern (ebp zero after PoolAlloc) does not apply here (the zero is already ecx and shared with y=0). No gain (4 = same, else worse): img->height=y after the loop (21), y declared outside/while/for(;;) forms, 0<height-y (20), y+1<=height (13), y<=height-1 (47), (y*65536) div (20), hm/ih/q locals inside the loop (4), ih for the iy test (204), ty/sy before iy (51) or before the x loop (4), b before a / ternary b (4), entry test swapped (9), alloc order / format store after palette (12/6), Convert ternary (17), signed y (8), if(height) wrapper (5). Left: only the y-loop edi restore (ours: head pad + exit copy; original: one `mov edi,ecx` before the back-edge jb) and y/src slot order.
// 2026-12-14 (iteration 158, rung 3b, ~17 compiles): still 4 norm lines, 1085 vs 1080 (the +5 is only the y-loop head pad `jmp; mov edi,[ebp+0xc]`). No gain (4 = same, else worse): src initialised from pixels (1083 bytes but 17 lines: moves the then/else layout, slots unchanged), const unsigned& H=height bound, break-form loop with ++y at the end, (unsigned)(int)height bound, hh=height-1 hoist, local fmt copy of format, height stored before width, sy inlined as (1.0f-ty) twice (25). Removing the post-loop height use keeps the pad, so the pad is the loop-head restore of the edi=height register variable, not the exit copy. Slot ranks still differ: original sy > x > dst > ty > y > src (low to high address), ours x > dst > sy > ty > src > y.
// 2026-12-18 (iteration 267): renamed FUN_004ac920 -> ResizeBilinear: bilinear rescale to width x height in 32-bit ARGB (decoding through DecodeArgb32
// when the image is not 4 bytes per pixel), then converts to `format`, or back to the old format when format is -1. Called as BitmapOps::Resize from
// src/unk_4a8ae0.cpp:88 (include/unk_4acd60.h:9 declares it there: a phantom row; lead for the header owner, with unsigned parameters, which the
// unsigned div/jb code needs). include/unk_4ab910.h still declares FUN_004ac920.
// 2026-12-18 (iteration 267, 3 compiles, nothing kept, 1085 / 886): slot-tie probes on sy (the original's lowest slot; NOTES iteration 265: a tie follows
// the order of last references): weights declared w2, w3, w0, w1 (900 differing) or w3, w2, w1, w0 (1078 B / 850 but 121 insns: the x87 weight block
// reorders, the y-loop pad stays), sy computed just before the x loop (identical).
// 2026-12-18 (iteration 268): defined as BitmapOps::Resize, the member LoadingScreen::Load calls (thiscall: image in ecx, the three arguments
// pushed, edx untouched), like its neighbours Downsample / Blit; parameters unsigned (the div / jb code). Inside, img->width/height/stride/bpp/
// bytesPerPixel/format/pixels/palette are the inherited width/height/pitch/bits/bpp/format/data/palette, the new size and format are newWidth /
// newHeight / outputFormat, the decode is fun_004ab910(this) as in Copy / Downsample (the original: mov ecx,esi with no edx) and the conversions
// are Convert() as in Save (previous text, `void __fastcall ResizeBilinear(ImgW5* img, int edx, unsigned int width, unsigned int height,
// unsigned int format)`: commit fcea41e). Bytes: 1085 / 886 -> 1088 / 884 (raw insdiff 190 -> 199 lines: `this` reloads at the y / x loop heads
// where the fastcall form, with its extra edx parameter, reloaded img like the original; int parameters, no casts on the members, int oldFormat,
// src initialised from data: the same or worse). Declared on VidImage instead (the class, not the view), the +4 symbols of the new
// prototype flip FUN_004a2440, LoadConfig and SnowFall::SnowFall; retiring the unused GameSound (include/unk_481390.h) and the unused
// DisplayMode::GetRefresh / GetRefreshCount accessors (include/rallytrophy.h) in four combinations did not settle all three (best: LoadConfig
// 9 bytes), so it stays on BitmapOps with no symbol change.
// 2026-12-18 (iteration 269): the decode is DecodeArgb32(this) (was the fun_004ab910 alias; previous text: commit 403cd46). Same 1088 / 884.
void BitmapOps::Resize(unsigned int newWidth, unsigned int newHeight, unsigned int outputFormat)
{
    struct PxQ { unsigned char b,g,r,a; };
    if (newWidth==(unsigned int)width && newHeight==(unsigned int)height) return;
    unsigned int oldFormat=format;
    unsigned int* src;
    if (bpp!=4) {
        src=DecodeArgb32(this);
        PoolFree(data); PoolFree(palette);
    } else src=(unsigned int*)data;
    format=7;
    data=(unsigned char*)PoolAlloc(newWidth*newHeight*4); palette=0;
    unsigned int* dst=(unsigned int*)data;
    for (unsigned int y=0; y<newHeight; ++y) {
        unsigned int fy=((y<<16)/(newHeight-1))*((unsigned int)height-1);
        unsigned int iy=fy>>16;
        unsigned int* a=src+width*iy;
        unsigned int* b;
        if (iy>=(unsigned int)height-1) b=a; else b=a+width;
        float ty=(float)(fy&65535)*0.0000152587890625f;
        float sy=1.0f-ty;
        for (unsigned int x=0; x<newWidth; ++x) {
            float hi0=255.0f,lo0=0.0f,hi1=255.0f,lo1=0.0f,hi2=255.0f,lo2=0.0f,hi3=255.0f,lo3=0.0f;
            unsigned int fx=((x<<16)/(newWidth-1))*((unsigned int)width-1);
            unsigned int ix=fx>>16;
            unsigned int one=1; if (ix>=(unsigned int)width-1) one=0; unsigned int j4=(ix+one)<<2;
            PxQ c0=((PxQ*)a)[ix], c1=*(PxQ*)((char*)a+j4), c2=((PxQ*)b)[ix], c3=*(PxQ*)((char*)b+j4);
            float tx=(float)(fx&65535)*0.0000152587890625f;
            float w0=(1.0f-tx)*sy, w1=tx*sy, w2=(1.0f-tx)*ty, w3=tx*ty;
            float blue=(float)c3.b*w3+(float)c2.b*w2+(float)c1.b*w1+(float)c0.b*w0+0.5f;
            float green=(float)c3.g*w3+(float)c2.g*w2+(float)c1.g*w1+(float)c0.g*w0+0.5f;
            float red=(float)c3.r*w3+(float)c2.r*w2+(float)c1.r*w1+(float)c0.r*w0+0.5f;
            float alpha=(float)c0.a*w0+(float)c2.a*w2+(float)c1.a*w1+(float)c3.a*w3+0.5f;
            if (*(int*)&blue<*(int*)&lo0) blue=0.0f; else if (*(int*)&blue>*(int*)&hi0) blue=255.0f; if (*(int*)&green<*(int*)&lo1) green=0.0f; else if (*(int*)&green>*(int*)&hi1) green=255.0f; if (*(int*)&red<*(int*)&lo2) red=0.0f; else if (*(int*)&red>*(int*)&hi2) red=255.0f; if (*(int*)&alpha<*(int*)&lo3) alpha=0.0f; else if (*(int*)&alpha>*(int*)&hi3) alpha=255.0f;
            int ib=RoundF(blue), ig=RoundF(green), ir=RoundF(red), ia=RoundF(alpha);
            *dst++=(((ia<<8|ir)<<8|ig)<<8)|ib;
        }
    }
    PoolFree(src);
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
        int w = *(volatile int*)&width >> xShift;
        int h = height >> yShift;
        int pw = 1;
        while (pw < width) pw <<= 1;
        int ph = 1;
        while (ph < height) ph <<= 1;
        if (pw != width || ph != height)
            throw std::logic_error(std::string("Trying to downsample bitmap which isn't power of 2."));
        int oldFormat = format;
        unsigned* src;
        if (bpp != 4) {
            src = DecodeArgb32(this);
            fun_004bd000(data);
        } else src = (unsigned*)data;
        fun_004bd000(palette);
        format = 7;
        unsigned* dst = (unsigned*)fun_004c1276(h * w * 4);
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
        fun_004bd000(src);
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
