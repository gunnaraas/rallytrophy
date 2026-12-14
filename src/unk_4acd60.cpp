#include <string>
#include <stdexcept>
#include <string.h>
#include <math.h>
#include "unk_4acd60.h"
#include "unk_4ab010.h"
#include "unk_481390.h"
#include "rallytrophy.h"

extern "C" unsigned int* __fastcall fun_004ab910(VidImage*);
extern "C" void __cdecl fun_004bd000(void*);
extern "C" void* __cdecl fun_004c1276(int);
extern void __fastcall ConvertImageFormat(ImgW5*, int unused, unsigned int format); // 0x4ab010
struct CvtTwin { void Conv(unsigned fmt); };
#pragma comment(linker, "/alternatename:?Conv@CvtTwin@@QAEXI@Z=?ConvertImageFormat@@YIXPAUImgW5@@HI@Z")
extern unsigned short DAT_00577bcc[];
extern float DAT_004e134c;
extern float DAT_004e138c;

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


struct TX { unsigned char b, g, r, a; };
// FUNCTION: RALLYTROPHY 0x4acd60
// Texel bytes via a plain struct (no Color EH state); output row cursor walks in the for-increment; ConvertImageFormat called through a thiscall twin so no edx is set.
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
            src = fun_004ab910(this);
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

struct QuadPoints {
    HudPoint positions[2];
    HudPoint uvs[2];
    DWORD tint;
    float alpha;
    QuadPoints() {}
    void Init(DWORD c) { tint = c; alpha = 1.0f; }
    ~QuadPoints() {}
};

extern "C" size_t __cdecl FUN_004c2414(const unsigned short* s);   // wcslen

// FUNCTION: RALLYTROPHY 0x4aa690
// The lw temp is assigned inside the else branch (not in the condition); keep decl order float line, word, int
// start, out, i.
// History: analysis/history/unk_4acd60.md
void WrappedGlyphFont::PrintWrapped(RenderDevice* device, float x, float y,
                                   const unsigned short* text, int flags, float sx, float sy)
{
    int n = (int)FUN_004c2414(text);
    if (n) {
        device->vf35((Sprite*)((char*)this + 0x48));
        QuadPoints quad; quad.Init(color);
        float line = DAT_004e134c;
        float word = 0.0f;
        int start = 0, out = 0, i = 0;
        for (; i < n; ++i) {
            unsigned short c = text[i];
            char separator = 0;
            if (c == 32 || c == 10) separator = 1;
            int advance = 0;
            if (c == 32) advance = spaceW;
            else if (!separator) {
                int index = c - firstChar;
                int glyph = 0;
                if (index >= 0 && index < mapCount) glyph = map[index];
                FontGlyph* g = glyphs + glyph;
                advance = g->b + g->w + spacing + g->a;
            }
            advance = (int)((float)advance * scaleX);
            if (separator || word + (float)advance >= wrapWidth) {
                float fa = (float)advance;
                float lw;
                if (word + fa >= wrapWidth) {
                    word = 0.0f;
                    for (int k = start; k < i; k++) DAT_00577bcc[out++] = text[k];
                    DAT_00577bcc[out++] = 10;
                    start = i;
                    --i;
                    line = DAT_004e134c;
                } else if (line + word >= wrapWidth) {
                    DAT_00577bcc[out++] = 10;
                    line = DAT_004e134c;
                } else {
                    lw = line + word; word = 0.0f;
                    for (int k = start; k < i; k++) DAT_00577bcc[out++] = text[k];
                    line = lw + fa;
                    DAT_00577bcc[out++] = text[i];
                    start = i + 1;
                }
            } else word += (float)advance;
        }
        if (word + line >= wrapWidth) DAT_00577bcc[out++] = 10;
        for (int k = start; k < i; k++) DAT_00577bcc[out++] = text[k];
        DAT_00577bcc[out] = 0;
        wrapping = 0;
        PrintWide(device, x, y, DAT_00577bcc, flags, sx, sy);
        wrapping = 1;
    }
}

// Transform each coordinate separately into a float before subtracting the two
// world-space points. These stores are significant on the x87.
static __forceinline void BoxWorldPoint(Vec3* o, const float* p, const float* m, const float* t)
{
    __asm {
        mov ecx, p
        mov edx, m
        mov eax, o
        mov ebx, t
        fld dword ptr [ecx]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x10]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x14]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x18]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x20]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x24]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x28]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fxch st(2)
        fadd dword ptr [ebx]
        fxch st(1)
        fadd dword ptr [ebx+4]
        fxch st(2)
        fadd dword ptr [ebx+8]
        fxch st(1)
        fstp dword ptr [eax]
        fstp dword ptr [eax+8]
        fstp dword ptr [eax+4]
    }
}

// NONMATCHING: RALLYTROPHY 0x4ad1d0
// 2026-11-17 (~80 compiles, 28 insns unchanged): left = centerB copy interleave + the r[0]/r[2] family and pb0 term/operand order (orig fld B.x for the x term but A for z/y; ours always fld B). Every operand order and paren shape folds to identical code; a __forceinline BxDot(a,b)/(b,a) helper only changes the sum shape (31 or 28); axis store reorders, decl swaps and float[3][3]/float[9] axes are worse.
// All 15 separating axes are implemented. Xform asm helper (BoxWorldPoint, x4) now gives the original ebp frame and the first 100 bytes exactly; 2853 -> 2526 differing bytes (built 2619 vs 3131; inner-scope worldA/worldB redeclared). Still differs: EH states / local layout (original frame 0xf4) and ~500 bytes of code not yet accounted for.
// Tried 2026-10-30 night: flat "if (fabs(p) > sum) return 0;" chain (all 15 tests), float/double temps for sum/fabs, !(<=) and empty-then forms, volatile r/a locals: 617-653 insns differ, worse than nested form (573). Original is an OBB-OBB test (not image code) whose compares are fxch/fcomp st(1)/fstp st(0), a[0]..a[8] and r[0]..r[8] in real frame slots (-0xb4.., -0xfc..) and fail blocks cross-jumped in groups of three; none of that reproduced.
// Tried 2026-11-01 re-pass: reusing outer worldA/worldB for the center transform (no inner redeclare) 573->504 insns differ; plain float[] for axes/centers/extents/projected (no EH objects) drops built to 2223 bytes and 718 insns (original has EH states 0,2,3 and 0xf4 frame, so some Vec3 locals are needed); hoisting all Vec3 to function scope, a/r arrays, a-before-r order: no gain. Gap is ~500 bytes of code (a/r in frame slots), far from permuter range.
// Pass 2026-11-13 (agent): 597 -> 407 insns differ (2741 -> 2917 bytes of 3131): r/a as float r[9]/a[9] (frame slots now exact), centerB hoisted to function scope after worldB (slot -0x48 exact; EH state order now differs), t/ra/rb locals for compares (cross tests give the fadd st,st(1) form; the original's fxch/fcomp st(1)/fstp st(0) compare still not reproduced). Open: fcomp form, x,z,y term order of r00/r02 (VC6 emits z,y,x), missing inline return-0 cleanups (original has 7 dtor pairs, we 3).
// Pass 2026-11-16 (agent): 407 -> 150 insns differ (2917 -> 2971 bytes of 3131): original test order is A axes, B axes, then 9 cross tests; named sum (float sm = ...; float s = ra; s += rb;) gives the fcomp st(1)/fstp form and fadd st,st(1); r0/r2/r3/r5/r6/r8 as C + (B + A) without the q temp. Open: original keeps 6 cloned return-0 epilogues (tests 1,2,3 and 13,14,15; tests 4-12 jump back to the first three), we merge to 2 (160 bytes); no source lever found (see REPORT).
// Pass 2026-11-16 round 28: 97 -> 33 insns differ (3133 -> 3131 bytes, size exact): dropped the inner scope braces and trailing return 0 (arrays, centerA, centerB now function scope after the radius test; centerB declared with its initializer, so the EH states match). Open: centerA/centerB init scheduling (~15 insns); r0/r2/r3/r5/r6/r8 term order x,z,y vs our z,x,y (operand swaps and assoc permutations make no difference).
// Pass 2026-11-16 round 30: 33 -> 28 insns differ (size exact): centerA built as `Vec3 centerA; centerA.x = boxA[0]; centerA.y = boxA[1]; centerA.z = boxA[2];` (x stays on the x87 stack, y/z int-copied like the original). r-term order already matches; only the centerA/centerB init schedule hunk remains (original does fadd x straight after fld; ours hoists the int loads into the gap). Tried: e/g/d/f variants (x via float temp, x add before/after copies, B before A) all lose the y/z reload or shrink 12 bytes.
// 2026-11-18: r[0..8] dot terms: plain-copy float locals (A.x,A.y,A.z,B.x for r0/r3/r6; only B.x for r2/r5/r8) flip which factor is fld'd and give the original's z,x,y term order (129 -> 63 differing bytes). Operand/paren/statement-chain/(float)(double) forms alone give IDENTICAL code. Open: B1 dot (axisB[1].z*delta.z + ...) wants axis-first x,y terms; 64 copy subsets x 6 term orders, chains and double casts all >= 63; centerA/B init hunk unchanged.
// 2026-11-18 round 2: centre init `double sx = centerA.x + boxA[3]; centerA.y += boxA[4]; Vec3 centerB = *(Vec3*)boxB; centerA.x = (float)sx;` (x add held in a double, stored after the B copy) 63 -> 37 bytes; remaining: ecx load of y one slot early, B[1]/B[2] stores one slot late. B1 dot: pointer locals (b1->, dp->), reference helpers Dot(a,b)/(b,a) in 3 term shapes, by-value helper (size grows), pz/px/py locals, double accumulator: all >= 63 (identical or worse).
// 2026-11-18 round 3 (~350 compiles, still 37 bytes): H3 (B1 dot) 64 plain-copy subsets x 3 term orders x 2 paren shapes = none below 37; H1/H2: one-expression double for y/z/B adds (all 31 masks), source-operand sx, centerB/x store moves, split centerB copy: none below 37 (most 53+).
// 2026-12-04 rung 10: 37 -> 21 bytes (3 insns, size exact). The dot hunk the 11-18 notes call "B1" is really pb0 (axisB[0] . delta, slots -0x90/-0x88/-0x8c): plain copies of delta.x/y/z and axisB[0].x give the original's `B0.x*d.x; d.z*B0.z; d.y*B0.y`. Evidence: across all 60 products the original loads the later-first-defined operand first (r/projected interleave in definition order) except axisB[0].y/.z, which rank below everything, and axisB[0].x/axisB[2].x, which rank above. Left: centre init schedule only (orig `fld lo.x; fadd hi.x` before the y/z int loads; centerB y/z stores one slot later). Tried without gain (~240 compiles): BoxView{Vec3 lo,hi} typed views with copy-ctor/assignment/elementwise init and operator+= for either box (identical to elementwise or worse), Vec3(x,y,z) ctor and temp, x sum written before/after the y,z copies as float/double/long double, 9 placements of the centerB copy and x store.
// 2026-12-08 (~50 compiles, still 21 bytes): centre init variants without gain: x sum as float/double/direct `(centerA.x + boxA[3]) * k` in the multiply (size 3104-3126, frame loses 12), sx before/after the y/z copies, y/z/x copies in 6 orders (only x,z,y keeps 3131, 28 bytes), B adds reordered (27), copy-ctor A (177), float temps for A.x/y/z, centerB elementwise before sx. Only the baseline's sx-after-copies shape keeps the frame; its load/fadd interleave is unchanged.
// 2026-12-08 (agent g2, ~40 compiles, still 21): int-indexed helper lever (SetC/AddC/CopyC/GetC(float* c, int k, ...)) on the centre init: A.y/z copies indexed or B copy elementwise (frame loses 12 bytes or +41 bytes), A.y/A.z/B.y/B.z adds in all 16 indexed/plain masks (best: A.z add indexed = 20 bytes, but it only flips that add's fld/fadd operand order, hunk 1 unchanged), x sum/store via GetC/SetC (identical or worse). No form moves the ecx/edx y/z loads after the x fadd.
// 2026-12-08 rung 7 (q1, ~45 compiles, still 21): types/forms without gain: reorder.py over the centre block (no better order), F3 POD for centerA/centerB (198+), centerB as elementwise/ref-copy/indexed copy (37-62), A as struct copy then x from boxA (47-2235), extents or axis copies moved before/after the centre block (568; axes position irrelevant), radius/delta/DAT*k expression forms (identical or worse), sx as (double)/swapped/float temp/accumulator (22-39). Hunk unchanged: orig `fadd x` before the y/z int loads, centerB stores interleaved with A.z.
// 2026-12-08 rung 89 ranking pass (~100 compiles, still 21): pointer copies pa/pb of boxA/boxB (top/mid/late, A/B/both: 37), float locals for A.y/A.z/B.y/B.z (1182-2600), x/hi/lo values as shared locals also reused in extentA/B (36-2650), float k = DAT_004e138c at 3 positions (3115-3125 bytes), centerA/centerB hoisted to function top in 4 orders (212-2334), split adds through locals (36-61). No ranking move shifts the ecx y load below the x fadd; all reverted.
// 2026-12-09 iteration 115, rung 1b (~25 compiles, still 21 bytes / insdiff 6): original centerB int stores are spread one per x87 gap (B.x, then B.y after fld A.z, B.z after fadd) and `mov ecx,A.y` follows the x fadd. Tried: centerB as elementwise stores interleaved between the A adds (3 shapes: 82 lines), centerB declared after/between the A adds (72-74), sx first / sx from boxA[0] with or without the A.x copy (78-86), accumulated `double sx = centerA.x; sx += boxA[3]` (10), A.y/A.z adds as `a = a + b` (6, identical), A.y through a float local (12), y/z/x copy order z,y,x (78). No call-fence lever applies (no call in the block; BoxWorldPoint is asm), no volatile member (all float* args).
// 2026-12-13 (iteration 126, rung 3b, ~50 compiles, still 21 bytes / insdiff 6): levers (i)/(j) and helpers on the centre init without gain: boxA[boxA ? n : n] folded reads on A.x/y/z, sx, A.y add, centerB copy (all identical, folded away); operand-swapped sx and A.y add (identical); sx first with A.x copy omitted (3119 bytes, y copy gets propagated into the add); F2 pun copy of A.y/A.z before/after sx (21, or 40 when centerB precedes the add); __forceinline SumX/CopyV/CopyYZ helpers (21, centerB helper 62, SumX as sole x source 3119); sx accumulated (39). The int loads of A.y/A.z are placed by the scheduler, not by source order.
// 2026-12-13 (iteration 128, rung 3b, ~60 compiles, still 21 bytes / insdiff 6): levers (k)/(l)/(m) on the centre init without gain: volatile stores as barrier (centerA.x/y/z store, centerB.x/y/z copy, dummy volatile re-stores after the B copy or A adds: 39-74 bytes, never fewer than 21); centerB or centerA built by a file-local Vec3-derived constructor (B ctor: identical 21; A ctor 177; ctor doing the whole A sum 3110 bytes); volatile y copy after an early sx (48 bytes/12 lines); x copy as volatile store with sx from boxA (3127 bytes, fadd right after fld as in the original but an extra int copy of x and y propagated); dead int temp for A.y (37 bytes). Orig order is fld x, fadd, then ecx/edx loads, with centerB.y/z stores one slot later; the scheduler keeps hoisting `mov ecx,A.y` above the fadd in every shape that keeps the 3131-byte frame.
// 2026-12-13 (iteration 140, rung 3b, ~40 compiles, still 21 bytes / insdiff 6): lever (s) local-count reactor: 1-8 initialised unused int locals and 1-9 initialised const float* aliases of boxA (inert, identical 6 lines); centre-init reorders (centerB copy before/between A adds, sx accumulated, sx stored before A.y/z adds, centerB elementwise, B.x sum via double): 6-86 lines, none below 6; extra double temp reusing centerA.y (lever t): identical. Left: `mov ecx,A.y` hoisted above the x fadd, centerB stores one slot early.
int FUN_004ad1d0(float* boxA, float* boxB, float* matrixA, float* matrixB,
                 float* positionA, float* positionB)
{
    Vec3 worldA;
    Vec3 worldB;
    struct F3 { float x, y, z; } extentA, extentB;
    BoxWorldPoint(&worldA, boxA + 6, matrixA, positionA);
    BoxWorldPoint(&worldB, boxB + 6, matrixB, positionB);
    Vec3 delta;
    delta.x = worldA.x - worldB.x;
    delta.y = worldA.y - worldB.y;
    delta.z = worldA.z - worldB.z;
    float radius = boxA[9] + boxB[9];
    if (delta.z * delta.z + delta.y * delta.y + delta.x * delta.x > radius * radius) return 0;
    Vec3 axisA[3];
        Vec3 axisB[3];
        axisA[0].x = matrixA[0];
        axisA[0].y = matrixA[1];
        axisA[0].z = matrixA[2];
        axisA[1].x = matrixA[4];
        axisA[1].y = matrixA[5];
        axisA[1].z = matrixA[6];
        axisA[2].x = matrixA[8];
        axisA[2].y = matrixA[9];
        axisA[2].z = matrixA[10];
        axisB[0].x = matrixB[0];
        axisB[0].y = matrixB[1];
        axisB[0].z = matrixB[2];
        axisB[1].x = matrixB[4];
        axisB[1].y = matrixB[5];
        axisB[1].z = matrixB[6];
        axisB[2].x = matrixB[8];
        axisB[2].y = matrixB[9];
        axisB[2].z = matrixB[10];
        Vec3 centerA; centerA.x = boxA[0]; centerA.y = boxA[1]; centerA.z = boxA[2];
        double sx = centerA.x + boxA[3];
        centerA.y += boxA[4];
        Vec3 centerB = *(Vec3*)boxB;
        centerA.x = (float)sx;
        centerA.z += boxA[5];
        centerB.x += boxB[3];
        centerB.y += boxB[4];
        centerB.z += boxB[5];
        centerA.x *= DAT_004e138c;
        centerA.y *= DAT_004e138c;
        centerA.z *= DAT_004e138c;
        centerB.x *= DAT_004e138c;
        centerB.y *= DAT_004e138c;
        centerB.z *= DAT_004e138c;
        {
            BoxWorldPoint(&worldA, &centerA.x, matrixA, positionA);
            BoxWorldPoint(&worldB, &centerB.x, matrixB, positionB);
            delta.x = worldA.x - worldB.x;
            delta.y = worldA.y - worldB.y;
            delta.z = worldA.z - worldB.z;
        }
        extentA.x = boxA[3] - boxA[0];
        extentA.y = boxA[4] - boxA[1];
        extentA.z = boxA[5] - boxA[2];
        extentB.x = boxB[3] - boxB[0];
        extentB.y = boxB[4] - boxB[1];
        extentB.z = boxB[5] - boxB[2];
        struct F3 projected;
        float r[9];
        float a[9];
        { float ax = axisA[0].x, ay = axisA[0].y, az = axisA[0].z, bx = axisB[0].x; r[0] = ay * axisB[0].y + (az * axisB[0].z + ax * bx); }
        r[1] = axisB[1].z * axisA[0].z + axisB[1].y * axisA[0].y + axisB[1].x * axisA[0].x;
        { float bx = axisB[2].x; r[2] = axisA[0].y * axisB[2].y + (axisA[0].z * axisB[2].z + axisA[0].x * bx); }
        projected.x = axisA[0].z * delta.z + axisA[0].y * delta.y + axisA[0].x * delta.x;
        a[0] = fabs(r[0]);
        a[1] = fabs(r[1]);
        a[2] = fabs(r[2]);
        { float t = fabs(projected.x); float sm = a[2] * extentB.z + a[1] * extentB.y + a[0] * extentB.x + extentA.x; if (t > sm) return 0; }
        { float ax = axisA[1].x, ay = axisA[1].y, az = axisA[1].z, bx = axisB[0].x; r[3] = ay * axisB[0].y + (az * axisB[0].z + ax * bx); }
        r[4] = axisB[1].z * axisA[1].z + axisB[1].y * axisA[1].y + axisB[1].x * axisA[1].x;
        { float bx = axisB[2].x; r[5] = axisA[1].y * axisB[2].y + (axisA[1].z * axisB[2].z + axisA[1].x * bx); }
        projected.y = axisA[1].z * delta.z + axisA[1].y * delta.y + axisA[1].x * delta.x;
        a[3] = fabs(r[3]);
        a[4] = fabs(r[4]);
        a[5] = fabs(r[5]);
        { float t = fabs(projected.y); float sm = a[5] * extentB.z + a[4] * extentB.y + a[3] * extentB.x + extentA.y; if (t > sm) return 0; }
        { float ax = axisA[2].x, ay = axisA[2].y, az = axisA[2].z, bx = axisB[0].x; r[6] = ay * axisB[0].y + (az * axisB[0].z + ax * bx); }
        r[7] = axisB[1].z * axisA[2].z + axisB[1].y * axisA[2].y + axisB[1].x * axisA[2].x;
        { float bx = axisB[2].x; r[8] = axisA[2].y * axisB[2].y + (axisA[2].z * axisB[2].z + axisA[2].x * bx); }
        projected.z = axisA[2].z * delta.z + axisA[2].y * delta.y + axisA[2].x * delta.x;
        a[6] = fabs(r[6]);
        a[7] = fabs(r[7]);
        a[8] = fabs(r[8]);
        { float t = fabs(projected.z); float sm = a[8] * extentB.z + a[7] * extentB.y + a[6] * extentB.x + extentA.z; if (t > sm) return 0; }
        float pb0; { float dx = delta.x, dy = delta.y, dz = delta.z, bx = axisB[0].x; pb0 = dy * axisB[0].y + (dz * axisB[0].z + dx * bx); }
        { float t = fabs(pb0); float sm = a[6] * extentA.z + a[3] * extentA.y + a[0] * extentA.x + extentB.x; if (t > sm) return 0; }
        { float t = fabs(axisB[1].z * delta.z + axisB[1].y * delta.y + axisB[1].x * delta.x); float sm = a[7] * extentA.z + a[4] * extentA.y + a[1] * extentA.x + extentB.y; if (t > sm) return 0; }
        float pb2 = axisB[2].x * delta.x; pb2 = axisB[2].z * delta.z + pb2; pb2 = axisB[2].y * delta.y + pb2;
        { float t = fabs(pb2); float sm = a[8] * extentA.z + a[5] * extentA.y + a[2] * extentA.x + extentB.z; if (t > sm) return 0; }
        { float t = fabs(projected.z * r[3] - r[6] * projected.y); float ra = a[6] * extentA.y + a[3] * extentA.z; float rb = a[1] * extentB.z + a[2] * extentB.y; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(projected.z * r[4] - r[7] * projected.y); float ra = a[7] * extentA.y + a[4] * extentA.z; float rb = a[0] * extentB.z + a[2] * extentB.x; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(projected.z * r[5] - r[8] * projected.y); float ra = a[8] * extentA.y + a[5] * extentA.z; float rb = a[0] * extentB.y + a[1] * extentB.x; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(r[6] * projected.x - projected.z * r[0]); float ra = a[6] * extentA.x + a[0] * extentA.z; float rb = a[4] * extentB.z + a[5] * extentB.y; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(r[7] * projected.x - projected.z * r[1]); float ra = a[7] * extentA.x + a[1] * extentA.z; float rb = a[3] * extentB.z + a[5] * extentB.x; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(r[8] * projected.x - projected.z * r[2]); float ra = a[8] * extentA.x + a[2] * extentA.z; float rb = a[3] * extentB.y + a[4] * extentB.x; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(projected.y * r[0] - r[3] * projected.x); float ra = a[3] * extentA.x + a[0] * extentA.y; float rb = a[7] * extentB.z + a[8] * extentB.y; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(projected.y * r[1] - r[4] * projected.x); float ra = a[4] * extentA.x + a[1] * extentA.y; float rb = a[6] * extentB.z + a[8] * extentB.x; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(projected.y * r[2] - r[5] * projected.x); float ra = a[5] * extentA.x + a[2] * extentA.y; float rb = a[6] * extentB.y + a[7] * extentB.x; float s = ra; s += rb; if (t > s) return 0; }
        return 1;
}
