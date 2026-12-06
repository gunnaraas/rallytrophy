// Bitmap font helpers 0x4aa430-0x4aac50 (GetWidth/Measure/Load) plus tiny stubs.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "unk_4aa430.h"
#include "rallytrophy.h"

void FUN_004b7670(unsigned short* dst, const char* src, int len); // 0x4b7670
extern "C" size_t __cdecl FUN_004c2414(const unsigned short* s);   // wcslen
extern unsigned short DAT_0057a7d8[];
extern float DAT_004e134c;
extern float DAT_00579bd0;
extern float DAT_00579bd4;
extern void __cdecl FUN_004aac00();

// FUNCTION: RALLYTROPHY 0x4aa430
float GlyphFont::GetWidth(const char* text, int raw)
{
    FUN_004b7670(DAT_0057a7d8, text, -1);
    return GetWidthW(DAT_0057a7d8, raw);
}

// FUNCTION: RALLYTROPHY 0x4aa460
// Was: NONMATCHING
// built 306 / orig 306 bytes, 2 differ (1 insn): original sums glyph b+w+a as (b+w)+a (add ebp,ecx; add ebp,[eax]); we emit b+a+w (memory operand first). tried cursor/decl/sum reorderings
// 2026-12-03: guarded do-while (if (i < len) { p = text; do {...; i++; p++;} while (i < len); }) fixed the cursor-store placement and the p++ tail (27 -> 2 bytes); ~60 sum spellings (locals, grouping, commuted, const/ref glyph, unsigned gw) all compile to the same b+a+w
// 2026-12-03 (agent): 14 more sum spellings (int temp chains, += per term, (float) cast of int sum, if (g->w) without gw local, gw-first, nested grouping) -> still b+a+w, 2 bytes
// 2026-12-03 (agent, round 2): FontGlyph::Extent()/static __forceinline Extent(const FontGlyph&) helpers, w-zero test inside helper, Total() member, const FontGlyph& local, field types (unsigned/long) in the struct, 40-round permute.py run: all still b+a+w, 2 bytes
// 2026-12-04 (rung 5): ~60 more compiles (all 6 term orders x grouping x w+=/w=w+/(float) wrappers, int ext temps, a-first locals, glyphs[gi] indexing, const/ref/deref spellings): all 2 bytes or worse; permute.py 320 rounds x10 (60+ min, seed 7) and reorder.py found no improvement; the compiler canonicalises b+w+a to b+a+w whatever the source spelling
// 2026-12-04 (loop): an inline/forceinline Advance(g, gw) / Advance(b, w, a) helper for the sum gives the same 2 bytes; Measure 0x4aa5a0 has the same b,a,w vs b,w,a sum order.
// 2026-12-04 (rung 6, context): ~38 compiles on FontGlyph typing (unsigned/short/long a,w,b; ABC-style unsigned middle; nested abc struct; Lookup() member helper), gw as unsigned/const&/late read, a/b/ab-first locals, int-temp + spacing folded into the int sum, sum with g->w in memory: unsigned fields or unsigned gw change float conversion (+11 bytes, worse), the rest stay b+a+w 2 bytes; 4acd60's b+w+spacing+a pattern has no tested w so it is not a twin
// 2026-12-04 (rung 7): 20 more compiles (split last term `idx = b+gw; idx += a; w += idx`, reused idx/gw/c as the int accumulator, float temp splits, counted left loop, w += x; w += a): all 2 bytes or worse; b+w+a still canonicalised to b+a+w
// 2026-12-04 (rung 10): ~210 compiles, still 2 bytes. Evidence: without the w test VC6 emits b,w,a for any source order (canonical: deeper memory operands first, CSE temps and locals last); the original's b,T,a is therefore a nested (b + w) + a that was never flattened. Measure's twin sum was fixed by exactly that (two float statements). For ints every natural spelling is merged first: locals in any order/scope, sum before the test, int/long/unsigned/__int64/enum/bitfield types, ABC-style unsigned w, reused idx, bool/assign-in-condition tests, forceinline value/reference/pointer/struct/class-operator helpers, dead second uses, labels, do-while(0). Only a write through a local pointer or reference (`int s = g->b + gw; int& r = s; r += g->a;`) or a one-trip loop keeps the order b,w,a, but s then becomes a real variable and every register rotates (53 bytes, same size) under 6 loop shapes and 12 declaration placements. A plain `for (i...) text[i]` loop scores the same 2 bytes as the guarded do-while and replaces it. Open: an unmerged int `+ a` whose result is still a compiler temp (ebp)
// 2026-12-05 (last-mile, ~60 compiles): 2 -> 0 bytes, exact. The glyph is re-read through `glyphs[map[idx]]` at every use (no `FontGlyph* g` local): VC6 then emits the sum as b, w, a (mov ebp,[eax+8]; add ebp,ecx; add ebp,[eax]) where the `g->` spelling gives b, a, w. It is enough that the `.a` term alone is spelled through the index (`g->b + gw + glyphs[map[idx]].a` also matches); any term order and a `gw` local are neutral. Not it: ABC-style `unsigned w` with (int) casts (35 forms), `*(int*)g`, `int* pa = &g->a`, int-array view, DEBUG_LOG between test and sum.
float GlyphFont::GetWidthW(const unsigned short* text, int raw)
{
    float maxW = 0.0f;
    float w = 0.0f;
    for (unsigned i = 0; i < FUN_004c2414(text); i++) {
        int notLast = i < FUN_004c2414(text) - 1;
        unsigned short c = text[i];
        if (c == ' ') {
            w += spaceW;
        } else if (c == '\n') {
            if (w > maxW) maxW = w;
            w = 0.0f;
        } else {
            int idx = c - firstChar;
            if (idx < 0 || idx >= mapCount) idx = 5;
            if (glyphs[map[idx]].w) {
                w += glyphs[map[idx]].a + glyphs[map[idx]].w + glyphs[map[idx]].b;
                if (notLast) w += spacing;
            }
        }
    }
    if (w > maxW) maxW = w;
    if (raw == 0) return maxW * scaleX;
    return maxW;
}
// FUNCTION: RALLYTROPHY 0x4aa5a0
// Was: NONMATCHING
// Old history:
// built 210 / orig 230 bytes: original keeps an 8-byte frame (height zeroed twice, stored via a stack temp before out[1]) and sums fiadd b,spacing,w,a (we emit b,spacing,a,w)
// 2026-12-04 (agent): w/h as a local struct { float w, h; } (8-byte frame, h in memory) and out[0] stored before out[1] gives the original's frame and the stack-temp int copy of h: 210 -> 222 bytes. Left: first h=0 store before the call is dead-store-eliminated (r.h*0, r.h=DAT, struct init, decl order all no effect, ~40 compiles), sum emits b,spacing,a,w vs b,spacing,w,a (all 12 spellings tried), final fstp [eax] / mov [eax+4],ecx order swapped
// 2026-12-04 (rung 10): the glyph sum as two float statements (`float adv = (float)g->b + spacing + gw; adv += g->a;`) gives the original's fiadd order b,spacing,w,a: VC6 canonicalises one expression (memory operands first, the CSE'd w last) but does not merge float statements. Left (2 hunks): the first h=0 store before the call, and the final fstp [eax] / mov [eax+4],ecx order
// 2026-12-05 (last-mile, 6 compiles): same 222 bytes / 189 differing, but the sum is now one plain expression: with the glyph re-read through `glyphs[map[idx]]` (the GetWidthW lever) `(float)a + w + b + spacing` gives the original's b,spacing,w,a without the two-statement split. Without the (float) cast: 224 bytes. The two open hunks are unchanged.
// NOTE: real signature is (out, text, sx, sy); the old (text, sx, sy, out) order was wrong
// 2026-12-06 (rung 10, ~15 compiles): 222 -> 230 bytes, exact. The 'out' pointer is the hidden return pointer of a by-value Vec2 (eax = out on return; the caller PrintWide 0x4a97f0 gets an extra EH state for it): `Vec2 size; size.x = 0; n = wcslen; size.y = 0; size.x = DAT; ... return size;`. The Vec2 local keeps the first x=0 store that float/struct locals dead-store-eliminated, and the copy ctor gives the y-then-x out stores. Now (text, sx, sy) returning Vec2.
Vec2 GlyphFont::Measure(const unsigned short* text, float sx, float sy)
{
    Vec2 size;
    size.x = 0.0f;
    int n = (int)FUN_004c2414(text);
    size.y = 0.0f;
    size.x = DAT_004e134c;
    for (int i = 0; i < n; i++) {
        unsigned short c = text[i];
        if (c == ' ') {
            size.x += spaceW * scaleX * sx;
        } else if (c == '\n') {
            size.x = DAT_004e134c;
            size.y += lineH * scaleY * sy;
        } else {
            int idx = c - firstChar;
            if (idx < 0 || idx >= mapCount) idx = 5;
            if (glyphs[map[idx]].w) {
                size.x += ((float)glyphs[map[idx]].a + glyphs[map[idx]].w + glyphs[map[idx]].b + spacing) * scaleX * sx;
            }
        }
    }
    size.y += lineH * scaleY * sy;
    return size;
}

// FUNCTION: RALLYTROPHY 0x4aabd0
void FUN_004aabd0()
{
    DAT_00579bd0 = 0;
    DAT_00579bd4 = 0;
}

// FUNCTION: RALLYTROPHY 0x4aabf0
void FUN_004aabf0()
{
    atexit(FUN_004aac00);
}

// FUNCTION: RALLYTROPHY 0x4aac50
int __cdecl FUN_004aac50(unsigned v)
{
    switch (v) {
    case 1: case 2: case 5: case 6: return 2;
    case 3: return 3;
    case 4: case 7: return 4;
    case 0: return 1;
    default: return 1;
    }
}

// FUNCTION: RALLYTROPHY 0x4aa9c0
void GlyphFont::Load(const char* name)
{
    char path[256];
    sprintf(path, "%s%s", name, ".tga");
    texture = new VidImage(path);
    sprintf(path, "%s%s", name, ".inf");
    File* f = new File(name, 0x81);
    f->Read(&spaceW, 4);
    f->Read(&spacing, 4);
    f->Read(&scaleX, 4);
    f->Read(&scaleY, 4);
    f->Read(&lineH, 4);
    f->Read(&firstChar, 4);
    f->Read(&mapCount, 4);
    f->Read(&glyphCount, 4);
    int n = glyphCount;
    unsigned short* ids2 = (unsigned short*)operator new(n * 2);
    ids = ids2;
    glyphs = (FontGlyph*)operator new(n * 0x1c);
    int m = mapCount;
    map = (unsigned short*)operator new(m * 2);
    for (int i = 0; i < n; i++) f->Read(ids2 + i, 2);
    for (int j = 0; j < n; j++) f->Read(glyphs + j, 0x1c);
    for (int k = 0; k < m; k++) f->Read(map + k, 2);
    f->Close();
    delete f;
}
