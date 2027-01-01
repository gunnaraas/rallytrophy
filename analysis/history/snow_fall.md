# Attempt history: src/snow_fall.cpp (formerly src/unk_474c50.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x474c50 `SnowFall::SnowFall(TextureLoader* loader, int count_)`

2026-11-22: 4 bytes, two independent loads (`[esp+0x10]` into ebx, `[esp+0x2c]` into ebp) swap before the
vertex-array new. It matched with the opaque BYTE-array Sprite; typing Sprite's fields in unk_481390.h flips this
scheduler tie (declaration-count effect, see NOTES.md "FUN_004a2440"). Typed headers win over the old match.
Strided field cursors model the six per-field vertex pointers (+0x2c steps). What made it exact: the counts and
both array pointers are read back through this->mesh (no volatile reloads), and the vertex loop is
`if (n > 0) { ...; int j = n; while (j--) {...} }`, which puts the cursor setup after the guard and reloads n
before this at the loop exit.
2026-12-04 (rung 5): still 4 bytes. ~40 hand variants (tail size from n/count_/count/drawCount/sizeof, `<< 5`, size temp, flakes via temp, new SnowFlake[n], threshold/size stores before the new, m-> vs mesh-> reads, count/drawCount order) did not flip the ebp/ebx reload order before the flakes new; permute.py 370 rounds (25 min) found nothing better.
2026-12-04 (rung 6): EXACT once the vertex loop moved into the forceinline free helper FillSnowVerts(mesh->vertices, n)
(the index helper and passing count also matched; ~50 other spellings of loop/alloc/order did not).
2026-12-14 (iteration 177): vertex-loop form changed `while (j--)` -> `for (int j = n; j > 0; j--)` (loop-polarity inversion, iteration 176): required once sound.h gains DeviceList (sound_dtor merge); EXACT again with the merged sound.h.

## 0x475030 (exact 2026-12-22, iteration 302)

```
// 2026-12-04 (rung 10): 21 -> 15 differing. The flake loop indexes `flakes[i]` (no hand-walked `p`): with the member
// re-read per store VC6 no longer pulls `p->v = v` up into the second `if`, so the u copy (mov eax / mov) now precedes
// the v fstp as in the original. All 15 left are frame-slot numbers, no instruction differs: the original has
// {u, cos value} at -4, the first fistp int alone at -8, {v, i home, angle, sin value} at -0xc, {rand fild temp, second
// fistp int} at -0x10; ours has {u, i, angle} at -4, {rand temp, first int} at -8, {v, both values} at -0xc. 432 scripted
// variants (every merge of u/v/angle/cos value/sin value into shared named floats, rand temp named or shared with
// either fistp int, function-level vs block locals, on both loop forms) and ~25 FloatToInt/helper/struct forms: none
// gives that layout. Model that fits ours: variables sorted by reference count (ties: first referenced), each takes
// the lowest free existing slot; the original needs the first fistp int allocated before angle, which no form gave.
// 2026-12-04 (rung 7): still 21 differing. Whole flake loop in a forceinline helper (with/without the n>0 guard, left-counter form) is worse (esi push hoisted into the prologue); u/v pick in a helper (SetUV, RandHalf x2), int-bit u store, float uv[2], *q alias, volatile u, v-first declaration: no change or worse.
// 2026-12-03 later: plain copy `float uu = u; p->u = uu;` 21 -> 18 differing (dummy copy, not kept) (still 3 slots; store order of v/u still swapped). Also tried: double u/v temps (393 bytes), double dv, vv copy, float* q, 3-float struct/array with u,v at +8/+0, extra function-level float, fall as float/double local: no slot change.
// Before 2026-12-03: 369 vs 372 (ternary folded the zero to fldz and shifted the slots). Now 372/372, 21 differing: two separate `if (rand() & 1) v = 0.5f;`
// ifs with u/v as zero-initialised locals give the original's memory slots and merge. Remaining: the original has a 4th
// frame slot (fild temp at ebp-0x10, ebp-8 unused; ours reuses ebp-8) and loads v (fld) before copying u via eax, then
// fstp p->v last; ours fstp's v first. Tried: u/v/vv/w declaration orders and positions (function-level too), float w[3],
// ternary forms (368 bytes), store order swaps, dummy third local: slot count and store order did not move.
// 2026-12-06 (rung 10, last mile): still 15, ~350 compiles, layout read from every variant. The slot sets are invariant under: a separate `j`/block-scoped counter for the sway loop, do/while/while loops, angle scope, cos/cosf/(float)cos and sin forms, explicit `__asm fld/fistp` on named block or function locals in all 24 declaration orders and with shared/separate floats and ints, 12 FloatToInt bodies, RandFixed/Rand14 helpers and named rand ints. Probes: with the sway loop compiled FIRST the rand temp joins the second fistp int and u/v land at -4/-0xc as in the original (so the original ranks the sway-loop variables above the flake-loop ones); reusing function-scope u for the cos value gives the original {u, cos} slot (19 bytes, other slots off). Not kept: no readable form reaches the original order cos, int1, i.
// 2026-12-06 (rung 1 pass): 6 more compiles, named cos/sin floats and named fistp ints in the sway loop (both, one, split), a pre-store of sway[1][i]: 15 -> 15 or worse (22-84); slot layout unchanged.
// 2026-12-08 (rung 10, ~110 /FAs probe compiles): still 15. Slot sets (ours {i,u,angle} {rand,int1} {v,cos,sin} {int2}, orig {u,cos} {int1} {v,i,angle,sin} {rand,int2}) are invariant under copies/self-assignments (dropped before packing), decl order/scope of u/v/angle/j, loop1 do/while/while/`SnowFlake* p = &flakes[i]`, sway loop in a forceinline helper, block-scoped or function-scope asm ints (h1), a later dead address-taken local, cos/sin split into blocks or a comma, RTM compiler. Only real memory refs move it (extra v stores, named int r). Closest: function-scope `float a` reused for u and the cos value gives the original {u,cos} slot at -4 (17); also reusing `b` for v and angle gives the original {v,i,angle,sin} set (19) but the rand temp still pairs with int1 and int1/that set swap places. A greedy packer (refs desc, most recent free slot) fits ours and 4 probes but no ref/tie order gives the original.
// 2026-12-08 (iteration 73 pass, 11 compiles): per-iteration int* locals at the sway loop top (both, cos-only, sin-only), named ci/si ints, float c/s temps (named, split, double cos/sin), do/while sway counter, named rand ints in the flake loop (one r, r0..r3, with p=&flakes[i]): all 15 (or worse 20-79); slot sets unchanged.
// 2026-12-09 (slot-packing pass, ~40 compiles): named int c for the cos store, v-before-u, function-scope ci/u,v/angle/i, separate j counter, brace blocks around loops/uv/sin store, named c/s floats (368, 79), double angle (26), static SwayEntry helper (17), int* sx/sz (105), a/b float reuse (19-24), else-forms and store reorders of u/v (21-171): none under 15. Slot sets unchanged. Slot-order reading: orig allocates cos value to the u slot (-4) before i/angle, i.e. the cos temp ranks above i; ours ranks i/angle above it, and rand pairs with int1 instead of int2. slotmap.py --lines is empty here (ebp frame); the build/slotmap/*.asm listing was used.
// 2026-12-09 (iteration 115, rung 1b): double cos/sin accumulated form (double angle, c *= scale; c *= kMaxFixed, same for sin): 26 differing (worse than 15), slot sets unchanged; call fence/volatile/inline-budget levers do not apply (all 15 bytes are frame-slot numbers, no instruction differs).
// 2026-12-13 (iteration 123, rung 3b, ~41 compiles): still 15 (size 372 exact), slot sets unchanged. New: named c/s floats or doubles (a,k,z: 15/80/15), sc/ss hoisted scale locals (82/95), (float)i, kTwoPiOver1024*i, const angle, ++i, 1024>i, do/while and while counters, separate k counter, function-scope angle/u/v/i in 5 orders, u/v decl interleaved (35/168), ternary u/v (163), cached count/flakes ptr (15/245), fall split (157), speed/phase *65536 and named sp, operand-order swaps of the sway and fall products: 15 or worse. Kept source unchanged.
// 2026-12-13 (iteration 142, rung 3b, ~46 compiles): still 15 (size 372 exact), slot sets unchanged. New: lever s (extra initialised int/float/two ints: no effect, no x87 order hunk here), lever t float accumulated c/s (`c *= ..`, one or both, reused angle: 15/17), lever o split-arm u/v and else-zero arms (163), int home via separate fild counter k (15), pointer-walk/q-alias/descending sway loops (85-107), (double)i angle (16), double-evaluated angle (60), int c/s named results (15), dead angle store (15), swapped u/v stores (21), cos-first/sin-first named floats (15/77): 15 or worse. Source unchanged.
// SYMBOL: ?InitParticles@SnowFall@@QAEXXZ
// Evidence: ev_800dc7eb32cefe8ec2cfa162ec766301b81de8754818d99bd94b0ab089235d9d.
// 2026-12-22 (iteration 297, 3 compiles): 1-3 redundant parenthesis pairs around the fall product (the period-4 paren count tie
// of StageGrid::Build, src/unk_40c790.cpp): 15 each, slot sets unchanged; the frame packing does not follow that count.
```

## 0x474f60 constructor: the loop-form switches (gone since iteration 308)

Moved from src/snow_fall.cpp on 2026-12-25 (iteration 358).

// fakematch: 2026-12-15 (iteration 239): Sprite::Assign 0x4a87f0 is declared for every Sprite user (include/sprite.h: the Car's material copy loop calls it,
// was the MaterialSprite::Assign phantom); `for (int j = n; j > 0; j--)` is the exact form again (`while (j--)` flips it). Same tie as iterations 177-180.
// fakematch: 2026-12-15 (iteration 241): GameView (and StageTable) left include/unk_481390.h (GameView is Game, include/unk_4303e0.h);
// `int j = n; while (j--)` is the exact form again (the `for (j > 0)` form flips it, 4 bytes). Same tie as iterations 177-180.
// fakematch: 2026-12-15 (iteration 245): AiBody, LoadTask and SessionObject left include/unk_481390.h (CarBody, TextureCacheState, VidImage);
// `for (int j = n; j > 0; j--)` is the exact form again (`while (j--)` flips it, 4 bytes). Same tie as iterations 177-180.
// fakematch: 2026-12-16 (iteration 246): OverlayImage left include/unk_481390.h (it is LoadingScreen, whose opaque rallytrophy.h view now declares
// SetBlend 0x4a9280); `int j = n; while (j--)` is the exact form again (the `for (j > 0)` form flips it, 4 bytes). Same tie as iterations 177-180.
// fakematch: 2026-12-20 (iteration 278): RaceDeviceSlots left include/unk_481390.h (its users call the RenderDevice) and four RenderDevice slots
// gained their parameters; `for (int j = n; j > 0; j--)` is the exact form again (`while (j--)` flips it, 4 bytes). Same tie as iterations 177-180.
// fakematch: 2026-12-20 (iteration 281): SceneTransform::Row / Row const are declared for every matrix user (include/scene_object.h, the
// `*(Vec3*)&m[n]` row casts retired); `int j = n; while (j--)` is the exact form again (the `for (j > 0)` form flips it, 4 bytes). Same tie as iterations 177-180.
// fakematch: 2026-12-20 (iteration 283): the CameraAxes view left include/view_object.h (CityLight::Render reads camera->Right() / Up());
// `for (int j = n; j > 0; j--)` is the exact form again (`while (j--)` flips it, 4 bytes). Same tie as iterations 177-180.
// fakematch: 2026-12-22 (iteration 302): the file's float constants are macros (InitParticles 0x475030 reads literals), eight symbols fewer;
// `int j = n; while (j--)` is the exact form again (the `for (j > 0)` form flips it, 4 bytes). Same tie as iterations 177-180.

Moved from the source on 2026-12-25 (iteration 361); a comment that no longer describes the code:

```cpp
// The vertex loop lives in the forceinline free helper FillSnowVerts
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline void SetSnowVertex(DWORD& color, Vec3& normal, float& u, float& v, float& u2, float& v2, float tu,
static __forceinline void FillSnowVerts(SceneVertex* v, int n)
// The vertex loop lives in the forceinline free helper FillSnowVerts(mesh->vertices, n); counts and array pointers
static __forceinline void CpV(Vec3& d, const Vec3& s){ d.x=s.x; d.y=s.y; d.z=s.z; }
```

2026-12-28 (iteration 364): the constructor's vertices: `vertex->normal.Set(...)` (a Vec3 member) replaces the component stores. The replaced lines:

```cpp
// One vertex of a flake's quad, each field by reference, as SetDropVertex of the rain classes: the references
// give the original's six per-field induction pointers.
static inline void SetSnowVertex(DWORD& color, Vec3& normal, float& u, float& v, float& u2, float& v2, float tu,
                                        float tv)
    color = 0xffffffff;
    // fakematch: 2026-12-25 (iteration 363, untagged until now): the pointer; normal.x = 0 and so on give 11 differing bytes in the constructor.
    float* n = &normal.x;
    n[0] = 0; n[1] = 0; n[2] = 0;
    u = tu;
    v = tv;
    u2 = 0;
    v2 = 0;
        SetSnowVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, 0, 0);
        SetSnowVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, 0.5f, 0);
        SetSnowVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, 0.5f, 0.5f);
        SetSnowVertex(v->color, v->normal, v->u, v->v, v->u2, v->v2, 0, 0.5f);
```

## Notes moved from the source (2027-01-01)

### SnowFall::SnowFall (0x474c50)

The reload tie (ebp / ebx) after the vertex loop depends on the declaration count modulo 64: 2 instructions off at 5 to 8
declarations more than now, exact elsewhere.

### SnowFall::InitParticles (0x475030)

The constants are literals. A `static const float` that is read as an object joins the compiler's "other
memory" group; with that group empty c2 counts every operand of an asm statement twice (0x10793c6f), so the
FloatToInt locals rank above i and the rand temps when frame slots are handed out.

### SnowFall::Update (0x4751b0)

Levers: rel declared before fx (x first, y/z after), camera position ints assigned after decls, SetPerspective's arguments via plain locals.

### SnowFall::Update (0x4751b0), the declaration order of qa to qd

Declared qa, qb, qc, qd: the original's unwind states 2 / 3 sit at the qb / qc slots.
