# Attempt history: src/window_rain.cpp (formerly src/unk_4766d0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x476be0 `void WindowRain::Init(RainScene* scene)`

Was: NONMATCHING, 955 vs 955 bytes, 31 bytes differ (cursor pointers cz/s/src, double dy steering).
955 vs 955 bytes; 72 -> 36 insns differ (cursor/idiom pass 2026-11-01).
Tried 2026-10-30 night: dy as a local, int copy of the vertex into a Vec3* w = &s->world (gets the ecx=&world.z base, frame size now matches; 127->72 insns); separate angle pointers, store reorders, indexed spots[j] did not add the original second induction pointer (edx=s) or its imm 100.0 stores; bounds-copy register rotation still differs.
Tried 2026-11-01: cursor float* cz=&s->world.z re-derived in the for-increment (keeps edx=s and ecx separate), dy declared after the right/up constant stores, drops loop as indexed dr=&drops[j]; 72->36 insns, size 955 matches. Left: bounds-copy register rotation (orig starts eax, ours edx; bounds.w/struct copy/vmd/reverse order no help), zero/imm store order in loop, add ecx,0x2c vs lea ecx,[edx+0x10]; volatile barriers on cz stores only reach 34.
Pass 2026-11-13: for-increment `cz = &(s + 1)->world.z, s++, src++` (8 -> 7 insns differ, 45 -> 41 bytes). ~120 store-order permutations, loop-init placement, `cz += 11`/char* strides (949 bytes), `cz += 0` tried: no better.
Pass 2026-11-16 (helper lever): inline-helper wrapping of 100.0 stores, 1.0/0.0 stores, vertex copy+zeros, dy placement, loop-init order: all stay 41 bytes / 7 insns; swapping angleA/cz[-3] or hoisting dy is worse (9-25 insns). Left: cmp ebp,edi above src load, 100.0 store order, lea vs add.
2026-11-18: `double dyd = cz[-1]-viewPos[0].y;` declared right after cz[1]=1.0f, `float dy = (float)dyd;` after the cz[2]/cz[5]/cz[4] stores (F2/F7): 41 -> 31 bytes, size 955. Failed: `if (n>0)` guard around loop (compiler hoists init anyway), cz += 11 in any order (949, merges s into ecx-0x10), cz = (float*)((int)cz+0x2c), s derived from cz, cz re-derived after s++ (35), 100.0 swap/chain (47), dx as double, ~240 store-order permutations of 100/cz1/cz2/cz5/cz4 + dyd position (none under 31). Left: cmp placement, 100.0 order, cz5/cz2 order, lea vs add.
2026-12-03: Update's idioms tried, no gain: do-while with separate `left` counter (931 bytes, 520 differ), `vc` local, `1 < viewCount`/`>= 2`/`!= 1`, dx/dy operand order, `a = b = 100.0f` chains, `cz[6] = cz[3] = 0` chains: all 31 bytes or worse.
2026-12-04 (rung 9): EXACT. 1.00 witness: loop byte-identical to 1.01 (pure source-shape problem). Indexed `RainSpot* s = &spots[j]` + `const Vec3& v = md->vertices[j]` let VC6 build the edx/ecx induction pair after the n>0 guard (add ecx,0x2c); `Vec3* w = &s->world` sets the ecx base at +0x10; right/up through the SetVec forceinline helper and the natural copy, angleA, angleB, right, up order fixed the stores (2 of 420 orders exact). Once exact, the int-typed obj/unk18 copies from permute.py became plain assignments.

## 0x4766d0 (exact 2026-12-22, iteration 308)

```
// 916 vs 924 bytes / 369 differing bytes. Continuous field streams, a guarded do/while, and delayed UV offsets
// approach the target quad layout; FPU/store scheduling still differs.
// Tried 2026-10-30 night: ~25 variants (volatile/plain vertices+color, guard placement, store/zero-reg order, u1/v1 hoist, tail store reorder); only the tail store order helped (49->45); the quad loop interleaves FPU stores across vertices and the 8-byte size gap is unexplained.
// Tried 2026-10-31 re-pass: cursor pointers declared reverse (v2,u2,v,u,normal,color) fixes the lea/register order; vx load hoisted above the guard (45->39); ~14 more variants (plain color, volatile u/v/u2, u1/v1 hoist, u0/v0 swap, for-loop) no better; original defers u/v fstp across vertices with pending 0x2c adds folded into disp (e.g. [edx-0x2c]).
// 2026-11-16: per-vertex store order found by random-permutation hill climb (size now exact 924, 344 -> 187 bytes, 34 -> 32 insns differ).
// Helper sweep: all four vertex-store groups are neutral; a helper for the four sprite-one stores reaches 182 bytes / 32 insns, but full-tail and combined sprite helpers are worse. Not merged (no instruction gain).
// 2026-12-08 (steering cleanup): volatile color cursor removed (plain DWORD*): 924/924, 185 diff -> 934/924, 338 diff; the volatile store bought 10 bytes of size and 153 diff bytes, restore if the rest ever matches.
// 2026-12-08 (cleanup pass 2, 5 compiles): color declared first / before normal, color as `vx[k].color` with an int k: 934-933 bytes, 342-351 diff, no gain over the plain pointer (338).
// 2026-11-11: counts, owner and array pointers through this->mesh (no volatile reloads) and the tail stores in the
// original order (unk70[2] and viewCount right after the unk60 block): 357 -> 344 bytes differ; the head now matches
// up to the quad loop, whose FPU/store interleaving is the remaining difference.
// 2026-11-18: double u0/v0 -> raw 95->146; double u1/v1 -> 161; u1/v1 swapped or u0 copy -> 95 (no gain); *v before *u -> 127. No stack-held-scale form applies here.
// 2026-12-05 (rung 10): 187 -> 185 bytes (32 -> 31 insns): cursor increments in the order color, normal, u, v, u2, v2 (the original's last add group, SnowFall's order); the increment order is a strong lever (other orders 512-655). Evidence: 1.00 loop byte-identical (pure shape). u1/v1 declared at the loop top (before vertex 0) gives the original's x87 sequence EXACTLY (fst u1 / fstp v1 spills before vertex 0's u/v), but every integer-store order tried with it scores worse (best 314, ~200-variant climbs, volatile or not). Indexed `vx[k].f` + `k++` per vertex makes the six IVs itself (lea order = reverse first use; colour first gives the original lea order) but hoists adds two-three vertices ahead (disp -0x58/-0x84, 921-947 bytes); SetN helper on the normal, per-store increments (SnowFall form), FillRainVerts forceinline helper (neutral), u1/v1 inline/at other positions: no gain. ebp=0 CSE ends at vertex 2's u copy: in the source, n2 precedes u2 and U2/V2 follow it.
// 2026-12-06 (rung 10, CullSphere/inline-member lever): not applicable as such: the ctor never touches 0xb8..0xcc (the base ctor call sets it; Init's bounds/flags copy is already exact). Inline EffectVertex member setters (SetFlat with three body orders) on `vx[k++]`, `vx++` and `vx[i * 4 + n]`: 807-1093 bytes, 735+ differ (VC6 keeps one vertex pointer; only per-field cursors give the original's six IVs). Hill climb over per-cursor increment positions inside each vertex plus the u1/v1 declaration positions (40 rounds x 8): 185 -> 178 only with scattered increments and z/y/x normal orders; not kept (no structure, worse to read).
// 2026-12-09 (rung 2, ~100 compiles, insdiff --norm 79 +/- lines before and after): the 10-byte gap is encoding only (243 vs 242 insns): the original keeps the zero in ebp longer, so vertex 1-2 zero stores are `mov [x],ebp` where ours are `mov [x],0` imm32. EH map and call sequence fine (base ctor is the same call). Random per-field increment positions (inline after each store vs grouped) and shuffled statement orders per vertex, u1/v1 at loop top or before vertex 1 (~100 scripted variants): best 93-96, none below 79.
// 2026-12-13 (iteration 123, rung 3b, ~40 compiles): chained u2/v2 zero stores, u1/v1 expression forms (commuted, double accumulate, readback, no u1 temp = 344 bytes / 77 insdiff lines, no v1 temp = 906 bytes / 91), i&12>>2, DWORD zero stores, for/while loop shapes (464-620 bytes, worse), vertex-0 colour store moved later (351 / 81): none beats 338 bytes / 79 lines. Still the ebp zero lifetime and vertex-0 colour store position; left unchanged.
// 2026-12-13 (iteration 143, rung 3b, ~6 compiles): hoisted `float zero = 0.0f` local for all zero stores: VC6 folds it back (934 bytes, 338 diff, 81 insdiff lines, no gain); still the ebp zero lifetime; left unchanged.
// 2026-12-14 (iteration 152, rung 3b, ~14 compiles): separate for(j) loop var without guard (186 insdiff lines), u0/v0 computed after vertex-0 zero stores or after its colour store (165), %4 for &3 (83), i++ before while test, chained normal zeros, colour store moved after normal[2]: none below 79 lines / 338 bytes; unchanged.
// 2026-12-14 (iteration 160, rung 3b, ~36 compiles): u1/v1 as accumulated sums (`v1 = v0; v1 += c; u1 = u0; u1 += c`, v first): 934 -> 927 bytes (+3 vs original), 338 -> 359 differing bytes, insdiff 79 -> 75 lines (kept, natural). Other forms: u1-only 933/73 lines, v1-only 933/69 lines (353 bytes), both u first 928/77, u0/v0 accumulated 928/103, u1/v1 at loop top or split 931-937/80-96, (float)(i%4) 944, count for dropCount in tail 929/133, int* colour, != loop test, u0/v0 operand commute, tail store reorders: no gain. Still the ebp zero lifetime and vertex 1-3 store interleave.
// 2026-12-14 merge review: NOT kept: `float v1 = v0; v1 += 0.0624f;` (and u1) is an accumulator spelling that only reschedules (steering, lever c); differing bytes also rose 338 -> 359. Code unchanged.
// 2026-12-17 (iteration 258, ~4 compiles, no source change): the CarRain finding (reference-helper stores rank before direct
// member stores) does not reach this loop: the head is already exact. Uniform per-vertex order normal, u2, v2, colour, u, v with
// u1/v1 after vertex 0: 911 bytes / 334 differing / insdiff 125 lines (vs 934 / 338 / 126; under size now, not kept); u1/v1 at
// the loop top or after vertex 0's u2/v2: 919 / 363 / 135. The residue stays the ebp zero lifetime and the vertex-0 colour store,
// which the original issues after vertex 1's normal / u2 / v2 (an x87-latency fill, not a source-order effect).
// 2026-12-18 (iteration 264, ~4 compiles, no source change): the CarRain helper lever on the vertex loop, uniform per-vertex
// order: forceinline SetFlat(normal, u2, v2) + direct colour/u/v with u1/v1 at the loop top: 919 bytes / 363 differing (x87 the
// original's, but the colour stores go early, ebp zero shorter); colour inside the helper too: 919 / 360; that with u1/v1 after
// vertex 0: 911 / 333 / 77 lines (under size: ebp keeps the zero longer than the original; x87 not the original's). Pointer-parameter
// helper stores do not rank ahead of the cursor stores the way CarRain's reference-parameter member stores do. Unchanged (934 / 338).
// 2026-12-18 (iteration 270, ~8 compiles, no source change): the CarRain register-ranking lever (tied cursors ranked by first
// in-loop increment) does not apply: all six cursors already get the original's registers (esi/edi are free here, ebp holds temps); the
// residue is the scheduling / ebp zero lifetime. Uniform per-vertex orders with u1/v1 at the loop top or after vertex 0 (raw
// insdiff -/+ lines vs 83 now): NPCUV top 919 B / 363 / 98, NPCUV after v0 911 / 334 / 79 (iteration 258's under-size form),
// NPUVC top 921 / 363 / 80, NPUVC after v0 915 / 351 / 87; vertex 2 as N-U-V-C-P / N-C-U-V-P (zero temp ending at vertex 2's
// normal, as the original) with vertex 3 uniform or C-U-V-N-P: 919-922 B / 353-358 / 85-93. Unchanged (934 / 338).
```

Moved from the source on 2026-12-25 (iteration 361); SetVec removed, whole-vector assignments (same bytes)

```cpp
// Inlined vector setter: its stores through the Vec3* keep VC6 from regrouping the right/up constants.
static inline void SetVec(Vec3* v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
        w->x = v.x;
        w->y = v.y;
        w->z = v.z;
// ----
        SetVec(&s->right, 1.0f, 0.0f, 0.0f);
        SetVec(&s->up, 0.0f, 1.0f, 0.0f);
```

Moved from the source on 2026-12-25 (iteration 361); a comment that no longer describes the code:

```cpp
// right/up go through the SetVec forceinline helper; keep the angleA, angleB, right, up store order.
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline void SetDropVertex(DWORD& color, Vec3& normal, float& u, float& v, float& u2, float& v2, float tu,
static __forceinline void SetVec(Vec3* v, float x, float y, float z)
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
        const Vec3& v = md->vertices[j];
        Vec3* w = &s->world;
        *w = v;
```

2026-12-28 (iteration 364): the constructor's vertices: `vertex->normal.Set(...)` (a Vec3 member) replaces the component stores. The replaced lines:

```cpp
// One vertex of a drop's quad. The loop writes through `vx`, one vertex pointer; the field
// references are what give the original's six per-field induction pointers (CarRain's loop has the same form).
static inline void SetDropVertex(DWORD& color, Vec3& normal, float& u, float& v, float& u2, float& v2, float tu,
                                        float tv)
    color = 0xffffffff;
    // fakematch: 2026-12-25 (iteration 363, untagged until now): the pointer; normal.x = 0.0f and so on give 11 differing bytes in the constructor.
    float* n = &normal.x;
    n[0] = 0.0f; n[1] = 0.0f; n[2] = -1.0f;
    u = tu;
    v = tv;
    u2 = 0.0f;
    v2 = 0.0f;
// The vertex loop writes through one EffectVertex pointer (`vx++` per vertex) and a helper that takes each field by
// reference. The two sprite colours are Sprite::SetColor.
        SetDropVertex(vx->color, vx->normal, vx->u, vx->v, vx->u2, vx->v2, u0, v0);
        SetDropVertex(vx->color, vx->normal, vx->u, vx->v, vx->u2, vx->v2, u1, v0);
        SetDropVertex(vx->color, vx->normal, vx->u, vx->v, vx->u2, vx->v2, u1, v1);
        SetDropVertex(vx->color, vx->normal, vx->u, vx->v, vx->u2, vx->v2, u0, v1);
```

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x476be0: "Cannot find rain_window object", "obj name: %s"

## Notes moved from the source (2027-01-01)

### WindowRain::Init (0x476be0)

Indexed `RainSpot* s = &spots[j]` + `const Vec3& v = md->vertices[j]` and `Vec3* w = &s->world` build the
induction pair;
keep the angleA, angleB, right, up store order.

### kRainFadeAt and kRainFadeScale (0x4e205c, 0x4e2060)

Two constants nothing in the image reads: 0.2 and 255 / 0.2, a fade-out of the alpha over the last 0.2 (inferred from the values;
exhaust_smoke.cpp has the same 0.2). The original's reader was a function the linker dropped; `extern` keeps them without one.

### WindowRain::Update (0x476fa0)

Matched: `d->age = (age = step + d->age)` (parenthesised chain gives fst/fstp) and a separate `left = n` loop counter (eax -> ebx copy).
