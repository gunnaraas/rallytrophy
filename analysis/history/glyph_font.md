# Attempt history: src/glyph_font.cpp (formerly src/unk_4aa430.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4aa460 `float GlyphFont::GetWidthW(const unsigned short* text, int raw)`

Was: NONMATCHING
built 306 / orig 306 bytes, 2 differ (1 insn): original sums glyph b+w+a as (b+w)+a (add ebp,ecx; add ebp,[eax]); we emit b+a+w (memory operand first). tried cursor/decl/sum reorderings
2026-12-03: guarded do-while (if (i < len) { p = text; do {...; i++; p++;} while (i < len); }) fixed the cursor-store placement and the p++ tail (27 -> 2 bytes); ~60 sum spellings (locals, grouping, commuted, const/ref glyph, unsigned gw) all compile to the same b+a+w
2026-12-03 (agent): 14 more sum spellings (int temp chains, += per term, (float) cast of int sum, if (g->w) without gw local, gw-first, nested grouping) -> still b+a+w, 2 bytes
2026-12-03 (agent, round 2): FontGlyph::Extent()/static __forceinline Extent(const FontGlyph&) helpers, w-zero test inside helper, Total() member, const FontGlyph& local, field types (unsigned/long) in the struct, 40-round permute.py run: all still b+a+w, 2 bytes
2026-12-04 (rung 5): ~60 more compiles (all 6 term orders x grouping x w+=/w=w+/(float) wrappers, int ext temps, a-first locals, glyphs[gi] indexing, const/ref/deref spellings): all 2 bytes or worse; permute.py 320 rounds x10 (60+ min, seed 7) and reorder.py found no improvement; the compiler canonicalises b+w+a to b+a+w whatever the source spelling
2026-12-04 (loop): an inline/forceinline Advance(g, gw) / Advance(b, w, a) helper for the sum gives the same 2 bytes; Measure 0x4aa5a0 has the same b,a,w vs b,w,a sum order.
2026-12-04 (rung 6, context): ~38 compiles on FontGlyph typing (unsigned/short/long a,w,b; ABC-style unsigned middle; nested abc struct; Lookup() member helper), gw as unsigned/const&/late read, a/b/ab-first locals, int-temp + spacing folded into the int sum, sum with g->w in memory: unsigned fields or unsigned gw change float conversion (+11 bytes, worse), the rest stay b+a+w 2 bytes; 4acd60's b+w+spacing+a pattern has no tested w so it is not a twin
2026-12-04 (rung 7): 20 more compiles (split last term `idx = b+gw; idx += a; w += idx`, reused idx/gw/c as the int accumulator, float temp splits, counted left loop, w += x; w += a): all 2 bytes or worse; b+w+a still canonicalised to b+a+w
2026-12-04 (rung 10): ~210 compiles, still 2 bytes. Evidence: without the w test VC6 emits b,w,a for any source order (canonical: deeper memory operands first, CSE temps and locals last); the original's b,T,a is therefore a nested (b + w) + a that was never flattened. Measure's twin sum was fixed by exactly that (two float statements). For ints every natural spelling is merged first: locals in any order/scope, sum before the test, int/long/unsigned/__int64/enum/bitfield types, ABC-style unsigned w, reused idx, bool/assign-in-condition tests, forceinline value/reference/pointer/struct/class-operator helpers, dead second uses, labels, do-while(0). Only a write through a local pointer or reference (`int s = g->b + gw; int& r = s; r += g->a;`) or a one-trip loop keeps the order b,w,a, but s then becomes a real variable and every register rotates (53 bytes, same size) under 6 loop shapes and 12 declaration placements. A plain `for (i...) text[i]` loop scores the same 2 bytes as the guarded do-while and replaces it. Open: an unmerged int `+ a` whose result is still a compiler temp (ebp)
2026-12-05 (last-mile, ~60 compiles): 2 -> 0 bytes, exact. The glyph is re-read through `glyphs[map[idx]]` at every use (no `FontGlyph* g` local): VC6 then emits the sum as b, w, a (mov ebp,[eax+8]; add ebp,ecx; add ebp,[eax]) where the `g->` spelling gives b, a, w. It is enough that the `.a` term alone is spelled through the index (`g->b + gw + glyphs[map[idx]].a` also matches); any term order and a `gw` local are neutral. Not it: ABC-style `unsigned w` with (int) casts (35 forms), `*(int*)g`, `int* pa = &g->a`, int-array view, DEBUG_LOG between test and sum.

## 0x4aa5a0 `Vec2 GlyphFont::Measure(const unsigned short* text, float sx, float sy)`

Was: NONMATCHING
Old history:
built 210 / orig 230 bytes: original keeps an 8-byte frame (height zeroed twice, stored via a stack temp before out[1]) and sums fiadd b,spacing,w,a (we emit b,spacing,a,w)
2026-12-04 (agent): w/h as a local struct { float w, h; } (8-byte frame, h in memory) and out[0] stored before out[1] gives the original's frame and the stack-temp int copy of h: 210 -> 222 bytes. Left: first h=0 store before the call is dead-store-eliminated (r.h*0, r.h=DAT, struct init, decl order all no effect, ~40 compiles), sum emits b,spacing,a,w vs b,spacing,w,a (all 12 spellings tried), final fstp [eax] / mov [eax+4],ecx order swapped
2026-12-04 (rung 10): the glyph sum as two float statements (`float adv = (float)g->b + spacing + gw; adv += g->a;`) gives the original's fiadd order b,spacing,w,a: VC6 canonicalises one expression (memory operands first, the CSE'd w last) but does not merge float statements. Left (2 hunks): the first h=0 store before the call, and the final fstp [eax] / mov [eax+4],ecx order
2026-12-05 (last-mile, 6 compiles): same 222 bytes / 189 differing, but the sum is now one plain expression: with the glyph re-read through `glyphs[map[idx]]` (the GetWidthW lever) `(float)a + w + b + spacing` gives the original's b,spacing,w,a without the two-statement split. Without the (float) cast: 224 bytes. The two open hunks are unchanged.
NOTE: real signature is (out, text, sx, sy); the old (text, sx, sy, out) order was wrong
2026-12-06 (rung 10, ~15 compiles): 222 -> 230 bytes, exact. The 'out' pointer is the hidden return pointer of a by-value Vec2 (eax = out on return; the caller PrintWide 0x4a97f0 gets an extra EH state for it): `Vec2 size; size.x = 0; n = wcslen; size.y = 0; size.x = DAT; ... return size;`. The Vec2 local keeps the first x=0 store that float/struct locals dead-store-eliminated, and the copy ctor gives the y-then-x out stores. Now (text, sx, sy) returning Vec2.

## WrappedGlyphFont::PrintWide 0x4a97f0 (exact since 2026-12-23, iteration 333)

Moved unchanged from the comment above the function.

```
// Readable port: draws the wide string glyph by glyph through the device (one vf68 call per glyph), keeping the
// unscaled pen position on the x87 stack. Control flow, calls and every float expression follow the original;
// register allocation and the exact x87 spill layout differ.
// 2026-12-06 (rung 10, ~75 compiles): 769 -> 776 bytes (orig 782), 547 -> ~400 differing bytes, 3 insns left. Evidence: the original
// stores x (pen) and y (baseY) to their homes BEFORE the vf35 call, penX/penY live in the Measure result's slots
// (size.x/size.y updated in place), `pen` is an x87 register variable (needs the named `left = pen + bearing` held
// across vf68, then `pen = left + advance`), advance is (float)b + spacing + w (fild/fiadd), and the quad stores go
// pos0.x, pos1.x, pos0.y, pos1.y. Measure now returns Vec2 (hidden return slot gives the extra EH state).
// Remaining: the original keeps `fmul 0.5` inside both y arms (join starts at `test ebp`), ours cross-jumps the fmul;
// tried per-arm /2, 0.5f, casts, double/float temps, ternary, loop-guard forms (none keeps both fmuls).
// 2026-12-08 (rung 3, ~30 compiles): the missing 6 bytes are that fmul 0.5 (original: A arm fmul; jmp to `test ebp`, B arm
// fmul; test; fsubp). No gain from: swapped if/else arms, separate x/y ifs (780 bytes, regs change), ternary on the whole
// or the subtrahend, shared `half` local (393), CenterOrigin forceinline helper / ternary subtrahend (782 bytes but 465
// differing, ebx/ebp swap), 0.5* operand order, count<=0 guard, while/countdown loops, cached lw/lh locals.
// 2026-12-09 (rung 2, ~65 compiles): 776 -> 782 bytes (= original), insdiff --norm 3 -> 0 lines, 9 differing bytes left.
// Levers: the extra parentheses in `size.y = y - ((size.y - size.y / sy) * 0.5)` stop VC6 cross-jumping the fmul 0.5 of the
// two arms (the arm's own fmul stays before the jmp, as in the original); `(glyph->w * scaleX) * sx` gives the original
// fmul order. Left: only frame slots, the original keeps pen in the dead `text` parameter slot (0x5c) and baseY in the local
// at 0xc, ours has them swapped (and `left` in its own slot). No change from: declaration order and placement of
// pen/baseY (top, before wcslen, before vf35, after quad, after Measure), y->baseY / x->pen in the size init, extra baseY
// references, left at function/loop scope, `pen += bearing` in place (768 bytes, 345 differing), ternary y (second flags
// test, ebx/ebp map shifts), comma-ternary, per-arm /2.0 /2 0.5f (1.0/2) (double) casts, float/double temps.
// 2026-12-09 (rung 1, ~95 compiles, /FAs slot names): ours has baseY=text slot, pen fresh, left=flags; VC6 defers the
// x87-register pen's home (pen gets the text slot only when baseY is gone, pen is volatile, or pen is not enregistered).
// No slot change from: pen refs in size init/newline, extra left/bearing refs, register/volatile, block scopes, if/else
// vs continue vs switch, inline float& AddTo, pen = left copy, one reused temp for bearing/advance/line/space advance.
// 2026-12-09 (rung 1 slot pass, ~75 compiles): target slots are bearing/advance=y, left=text, baseY=new, pen=text (shared with
// left). Memory locals pack by weighted count (needs bearing > left > baseY; ours baseY > bearing > left), then the x87 pen.
// Probes that reach the target slots but change code: baseY stored before wcslen (29 bytes) or before the wrapping test;
// extra real refs ranking bearing > left > baseY (+8 bearing, +4 left; +1/+4 gives left > bearing and left takes y).
// No change: self-assignments, t/u reused temps (x87-only roles add no rank), `w == 0` continue, `count != 0` /
// wrapping-else bodies, one-line pen/baseY decl, line temp removed, address-taken baseY.
// 2026-12-09 (rung 5, ~230 compiles): permute.py (2 seeds, 26 rounds), reorder.py (10 rounds), declorder.py (no asm groups) and 6 own variants
// (pointer/do-while loops, pen as x reference, left folded into pen, bearing+pen operand order, pen/baseY decl order): best stays 9 differing bytes at 782.
// 2026-12-09 (rung 6, 93 compiles): not a symbol-table reactor: 0..30 unused typedefs at the file top, after the last include, and 0..30
// dummy static functions right before PrintWide all leave 9 differing bytes at 782 (other 52 functions stay exact).
// 2026-12-13 (iteration 129, rung 3b, ~45 compiles): still 782 bytes, 9 differing (slots only). No change from: pen/baseY in a file-local
// struct (all three forms; both moved = 86 bytes), baseY declared after vf35, pen assigned late, y/baseY merged in place (774, 510), p/text pointer
// loops (784-799), swapped left/advance operand order, double left/bearing, pen=left;pen+=advance (95), left+=bearing (15), dummy bearing=bearing.
// 2026-12-13 (iteration 130, slot study, ~30 compiles / ~350 probe functions, see NOTES "stack slots" study): counts are post-CSE, pre-tail-merge, flat
// (loop/if weight 1, `+=` = 2): baseY 4, bearing 3, advance 3, left 2, x87 pen = 3 home refs packed last. Target slots need left +2 and bearing +1
// (measured exact slots); only cross-jumped duplicates add refs code-neutrally and none fits here. No change: left/bearing reused for x87-only line/space
// advance (byte-identical, no rank), volatile baseY/left/bearing, baseY as float[1]/struct, baseY declared before wcslen, phantom (void)/copy/CSE refs.
// 2026-12-13 (iteration 142, rung 3b, ~10 compiles): still 782 bytes, 9 differing (slots only). No change: continue instead of `if (w != 0)`, split
// clamp `if (index<0) ..; else if (index>=mapCount) ..`, size.x = size.x + .., (float)glyph->a, advance + left. w>0 / w<0 duplicated body: 968 bytes (767 differing).
// 2026-12-14 (iteration 166, rung 3b, ~4 compiles): still 782 bytes, 9 differing (slots only), insdiff --norm 0 lines. New context (merged TU, typed Sprite, static buffers) changes nothing: pointer loop `for (p = text; count > 0; p++, count--)` 776 bytes/82 differing; vf35 before pen/baseY decls 40 differing; quad.scale/color store order swapped 9 (unchanged).
// 2026-12-18 (iteration 268, ~9 compiles, levers of iterations 264-267): still 782 / 9 (slots only). Lever (d) probe: pen and left as
// one variable (`pen += bearing; ... pen += advance;`) puts every slot where the original has them (pen in the text slot, baseY at
// 0xc, bearing / advance in y) but pen leaves the x87 stack (768 / 345, as 2026-12-09), and `left += advance; pen = left;` is the
// same 768 / 345: the original ranks pen's home above baseY while keeping pen an x87 variable in the loop. Probes (lever (a), count
// ties): an extra read of pen after the loop is an x87 read (788 B, slots unchanged); baseY without its final store (3 refs, probe
// only) keeps baseY in the text slot. Lever (b): bearing / advance written at each use (CSE) identical. Final stores swapped:
// identical; newline `size.y` before `baseY`: 17.
// 2026-12-22 (iteration 302, c2 slot rule, NOTES): locals are placed by size, then by reference count (highest first; on a tie the one that
// reached the count first). Ours: baseY 4, bearing / advance / pen 3, left 2, so baseY takes the free `text` parameter slot. The original
// needs pen or left placed before baseY, e.g. pen with 4 counted references. No natural source found.
// 2026-12-23 (iteration 324, 9 differing, unchanged): traced pen and left as one variable (`pen += bearing; ... pen += advance;`, 9
// spellings, all identical, 768 bytes): pen then lives across the vf68 call and is not offered to the x87 stack at all, so the
// original has two variables here (pen not live across the call, left sharing pen's home slot).
// 2026-12-23 (iteration 331, 101 forms): body unchanged (9 bytes). `left = x` at the top with `pen = left` (96 mixes of place, newline, space and end
// forms): 68 to 268 raw lines, 18 now: pen = left is copy-propagated or pen lives across the call. Glyph body written twice (5): 39 to 301, not merged.
```

Moved from the source on 2026-12-25 (iteration 361); an unused helper, no caller left.

```cpp
// Transform each coordinate separately into a float before subtracting the two
// world-space points. These stores are significant on the x87.
// World position of a box point: the point times the rotation rows of m, plus the translation t.
// asm-kept: the original's hand-written x87 block: nine products, then fxch st(2); faddp st(5); faddp st(3); faddp st(1), the same instructions at 224 places
// of the binary. VC6 compiles the plain C++ sums one at a time (faddp st(1) only; control compile 2026-12-24, iteration 344).
static inline void BoxWorldPoint(Vec3* o, const float* p, const float* m, const float* t)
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
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
            cursor.x = lineStart.x;
            cursor.y = lineStart.y;
            cursor.z = lineStart.z;
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline void BoxWorldPoint(Vec3* o, const float* p, const float* m, const float* t)
```

## Notes moved from the source (2027-01-01)

### file 0x4a9520

```text
The WrappedGlyphFont/GlyphFont text module, one translation unit (0x4a9520..0x4aac20, ending at the ctype<wchar_t>::id pair).
Evidence: 0x579bd8 (Printf text), 0x579fd8 (its wide copy) and 0x57a7d8 (Print/GetWidth/DrawNameTag wide copy) are
referenced only from this range (0x4a974b..0x4a97d3, 0x4a9b09/0x4a9b29, 0x4aa439/0x4aa44d), so they are file-statics of
one source file; the three buffers are contiguous in .bss.
The sprite's colour is indexed through its array: indexing the member itself costs 34 bytes in DrawNameTagWide.
```

### g_printText 0x57a7d8

```text
The definitions without initialiser are in the original's order: with a precompiled header the compiler
lays them out from the last to the first.
```

### WrappedGlyphFont::CreateTexture 0x4a9660

```text
Uploads the font image as the glyph atlas texture and sets up the atlas material.
A local reads sprite.flags right after the texture store, because the original loads it before the zero stores.
```

### WrappedGlyphFont::PrintWide 0x4a97f0

```text
Draws a wide string glyph by glyph at (x, y), scaled by sx and sy; the pen position is kept unscaled. With flags bit 0 the text is centred on (x, y),
otherwise it grows and shrinks about its own centre. A character that the font lacks is drawn as entry 5 of the map.
pen is one variable (no `left`) and the scaled steps are written out at each use, as in the sibling Measure 0x4aa5a0. With a
`bearing` local, `pen += bearing` and the later `pen += advance` are fused into one tree behind the vf68 call, and pen then
leaves the x87 stack (768 bytes).
History: analysis/history/glyph_font.md
```

### WrappedGlyphFont::DrawNameTagWide 0x4a9b40

```text
Compute depth first, then `Vec3 cursor = *(const Vec3*)position;`; Vec3 copies are component-wise `.x = .x`
assignments. Keep all four colour stores before the normals, u2 stores before v2, and `if (count > 0) for (...)`
around the loop. Draws a wide string as camera-facing glyph quads (a player's name tag), one DrawQuad per glyph.
History: analysis/history/text_renderer_name_tag.md
```

### WrappedGlyphFont::GetWidthW 0x4aa460

```text
Re-read the glyph through `glyphs[map[idx]]` at every use (no FontGlyph* local) so the sum is emitted b, w, a.
Guarded do-while: `if (i < len) { p = text; do {...} while (i < len); }`.
History: analysis/history/glyph_font.md
```

### WrappedGlyphFont::PrintWrapped 0x4aa690

```text
Breaks the text into lines of at most wrapWidth pixels (in g_wrappedText) and prints them.
The lw temp is assigned inside the else branch (not in the condition); keep decl order float line, word, int
start, out, i.
History: analysis/history/boxes_overlap.md
```

### FontPen::end 0x579bd0

```text
0x579bd0, where the last printed line ended (unscaled x, base y; read by GetDefaultPoint 0x439080). The original guards its
destructor, which VC6 does for static data members; the class name is ours.
The member is kept out of include/glyph_font.h: a static member there renumbers the _$E symbols of every includer.
The _$E block is the initialiser of the static member (wrapper 0x4aabc0, ctor thunk 0x4aabd0, atexit registration 0x4aabf0,
guarded empty destructor 0x4aac00).
```

## 2027-01-01: PrintWide 0x4a97f0, the centre of the scaled glyph

12,996 forms of the four lines: each exact one has a pair of parentheses without meaning somewhere in them, so the tag stays.

## 2027-01-02: PrintWide 0x4a97f0

6,400 more forms of the four lines without needless parentheses (order, `/ 2`, `0.5f`, casts, both branch orders): none exact, the best differs in 9 instructions.
Without the parentheses the compiler merges the multiplication by 0.5 of the two branches; the original merges only the subtraction.

## PrintWide 0x4a97f0, 2027-01-02: the cause of the parentheses, the tag stays

Without them the two arms end in the same `fmul 0.5` and the compiler merges the tails. It does not when exactly one of the two y lines has one value copy more.
The x line now has the same parentheses as the y line; same bytes. About 535 forms without parentheses (helpers, casts, `/ 2.0`, locals, Vec2 operators): none exact.
