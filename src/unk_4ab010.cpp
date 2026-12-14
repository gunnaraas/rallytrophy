// Image format conversion (0x4ab010): decodes to 32-bit via 0x4ab910, repacks to the requested format.
#include <string>
#include <stdexcept>
#include <string.h>
#include "unk_4ab010.h"

extern char* PTR_s_Out_of_memory_0050216c;
extern unsigned int* __fastcall FUN_004ab910(ImgW5* img, int unused);
extern void* __cdecl PoolAlloc(unsigned int bytes); // 0x4c1276 (operator new)
extern void __cdecl PoolFree(void* p);              // 0x4bd000 (operator delete)

struct AStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    void Assign(const char* s, unsigned int n);
    AStr(char* const& s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { ptr = 0; len = 0; res = 0; Assign(s, strlen(s)); }
    ~AStr() {}
};
#pragma comment(linker, "/alternatename:?Assign@AStr@@QAEXPBDI@Z=?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z")
struct CStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    bool Grow(unsigned int n, bool trim);
    void Eos(unsigned int n);
    CStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) {
        ptr = 0; len = 0; res = 0;
        unsigned int n = strlen(s);
        if (Grow(n, true)) { memcpy(ptr, s, n); Eos(n); }
    }
    ~CStr() {}
};
#pragma comment(linker, "/alternatename:?Grow@CStr@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Eos@CStr@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
// Bytes per row of a packed image, rounded up to whole bytes.
static inline int RowBytes(int bpp, int width) { return (bpp * width + 7) >> 3; }
// Pixel format code with its byte and bit depth.
static inline void SetFormat(ImgW5* img, int format, int bytesPerPixel, int bpp) { img->format = format; img->bytesPerPixel = bytesPerPixel; img->bpp = bpp; }
// One grey palette entry.
static inline void SetGrey(unsigned char* p, int i) { p[0] = (unsigned char)i; p[1] = (unsigned char)i; p[2] = (unsigned char)i; }
// Green channel of a 32-bit ARGB pixel, used as the grey level.
static inline unsigned char Green(unsigned int argb) { return (unsigned char)(argb >> 8); }
// Storage for a 256-entry RGB palette.
static inline unsigned char* NewPalette() { return (unsigned char*)PoolAlloc(0x300); }
#define ALLOC0(d, T, n) d = (T*)PoolAlloc(n); img->pixels = (unsigned char*)d; if (!d) throw std::logic_error(*(std::string*)&CStr(PTR_s_Out_of_memory_0050216c))
#define ALLOC(d, T, n) d = (T*)PoolAlloc(n); img->pixels = (unsigned char*)d; if (!d) throw std::logic_error(*(std::string*)&AStr(PTR_s_Out_of_memory_0050216c))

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
void __fastcall ConvertImageFormat(ImgW5* img, int edx, unsigned int fmt)
{
    if (fmt == (unsigned int)img->format) return;
    unsigned int* src = FUN_004ab910(img, edx);
    PoolFree(img->pixels); // guess: extraout_ECX args; likely the old pixel/palette buffers
    PoolFree(img->palette);
    img->palette = 0;
    img->pixels = 0;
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
        img->bytesPerPixel = 2; img->bpp = 16;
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
        img->bytesPerPixel = 2; img->bpp = 16;
        unsigned short* d; ALLOC(d, unsigned short, n * 2);
        unsigned short* dd = d; unsigned int* sp = src;
        for (; n > 0; n--) {
            unsigned int v = *sp++;
            *dd++ = (unsigned short)((v >> 16) & 0xf000 | (v >> 12) & 0xf00 | (v >> 8) & 0xf0 | (v >> 4) & 0xf);
        }
        PoolFree(src);
    } else if (fmt == 7) {
        SetFormat(img, 7, 4, 32);
        img->pixels = (unsigned char*)src;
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
        img->pixels = (unsigned char*)src;
    }
    img->stride = RowBytes(img->bpp, img->width);
}
