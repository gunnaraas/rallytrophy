# Attempt history: src/parallel_shadow.cpp (formerly src/unk_46fdf0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4701b0 `void BuildColourLuts(const Vec3* light)`

Builds the three 256-entry colour tables (B, G, R) from the light colour.
Was: NONMATCHING, 514/514 bytes, 12 differing: the only
difference is that the stack slots of `c` (original [ebp-4]) and `limit` (original [ebp-8]) are swapped. History:
508 vs 514 before `limit = 1 - channel` became a hoisted local assigned after the zero test and the scaled
channels a Vec3 block (the original reuses the dead argument slot for the loop counter). Tried 2026-12-03: limit
declared before/after c, with/without initialiser, int i first, c as a by-value parameter; slot order did not move.
Later 2026-12-03: also tried c/limit as defaulted by-value params (either order), `limit = 1 - c`, limit first, do-while loop, scope blocks, c assigned late: 12 diff or size changes.
2026-12-04 rung 7 (agent, ~40 compiles): only the c/limit slots of the inlined BuildLut differ (orig c [ebp-4], limit [ebp-8] sharing the fistp temp). Decl order/init points, i first, else-scoped limit, compare direction, c+f, f outside the loop, channel read directly, const float& limit, dim copy, limit inlined as 1-c: 12 bytes or worse; {limit,c}/{c,limit} local struct 14/16. Untested: a nested inline helper for the loop body.
2026-12-04 rung 10 (~100 mini-bench compiles): exact. The slot pattern (c fixed at [ebp-4] in all three loops, limit and the fistp temp alternating between -8/-c, counter temp in the argument slot, frame 0x18) is what VC6 gives when `c` and the loop counter are function-scope locals shared by the three loops and only `limit` is per-loop; per-loop c pools with limit (ours before), function-scope c alone takes the argument slot. Ruled out: local names, decl order, nested loop-body helpers and their argument orders, parameter order/kinds, c as array/struct/volatile, extra uses of c (change code).

## 0x470610 `void ParallelShadow::Create(ShadowEngine* engine, int size)`

Allocates the shadow texture: a render target when the device can draw into textures, else a texture
filled by the software rasteriser through a system-memory copy.
Was: NONMATCHING, 715/715 bytes, 136 differing (volatile unk70 stores). History:
2026-11-17: dropped volatile on unk60 (insdiff 16 -> 14 lines, 136 bytes, 7 insns); only unk70 stays volatile. Tried: Z4/SpInit/per-arg-return __forceinline store helpers, group reorders (all worse, 8-20 insns).
2026-11-18: volatile unk70 removed = 168 bytes (worse than 136, kept); flat stores in any group order, per-group/whole-block __forceinline helpers, St() per-store helpers, Sprite inline members, stores as call-arg helper returns (232), tex/size arg forms, late factory decl (600) all give the same 168 or worse: the scheduler sinks every plain store below the call setup regardless of source position.
Same size (715); older best candidate had 131 differing bytes. Volatile unk60 and unk70 stores move the call-setup
schedule closer to the target's interleaving. Adding volatile unk40 stores regresses to 155 differences; volatile
unk40 alone gives 165, and volatile unk18/unk24 gives 182.
Tried 2026-10-30 night: passing size directly instead of w/h locals in CreateRenderTarget (no change, same 8 insns); original hoists the push ebx/ecx/ecx arg pushes into the middle of the field-store run, which no source reorder tried reproduces.
Tried 2026-10-31 pass 2: all 2x128 volatile-group subsets per arm (best 7 insns with only unk70 volatile, 136 bytes), volatile factory/self/size/tex, zero-flag local, ok-var, w/h order and h=w chains, late tex/factory; permute.py -r 40 found nothing below 8. Original interleaves the arg pushes (0,h | w | tex) and vtable load between store groups; ours always clusters them at the call or hoists the whole setup too early.
Tried 2026-11-16 (round 22): comma-expression stores inside the CreateRenderTarget args, all 56 monotone placements of 5 store groups over the 4 args (with and without volatile unk60/unk70): all score identically (the scheduler ignores source position); sp-> pointer alias, helper-free no-volatile (12 insns), w/h assigned in-arm, factory local late, size direct, swapped unk18/unk24: no gain. Stays 131 bytes / 8 insns.
2026-12-05 rung 10 (~30 compiles): exact, volatiles removed. The four colour quads are written through an inline setter with float parameters (SetColour): VC6 hoists the next call's argument pushes above plain constant stores (all of them, the 168-byte form) but not above stores of a float inline argument, and it takes all four quads as setters to get the original's push/store interleave (any subset: 133-173). unk18/unk24 = 1 are written before the first quad (the original loads the 1 ahead of the unk40 stores; the stores themselves still sink below unk60). Evidence: 1.00 has the same interleave with other constants (0.5f, 0x12), so one shared source shape; LoadCars' SetQuad4 note.

## 0x4721b0 `void ParallelShadow::RasteriseObject(ModelObject* obj)`

Marker until 2026-12-22 (iteration 296), now `// FUNCTION: RALLYTROPHY 0x4721b0`:
// NONMATCHING: RALLYTROPHY 0x4721b0
// 2026-12-03: moving At(0) before/after the m[13] store, m13 as accumulator/double/comma form, verts declared after/before the asm block, volatile read before asm - none better than 41 bytes.
// 2026-11-18 (not kept): reading the vertex count in C++ (`int vc = mesh->vertexCount; if (vc <= 0) goto clear_done;`) with the asm clear loop then relying on vc being left in ecx puts the mesh/verts spills after the count load like the original, and with the p2 sums as statement chains (`qe = m[4]*v2->y; qe = m[0]*v2->x + qe; qe = m[8]*v2->z + qe; x = qe + m[12];`) reaches norm 2 / raw 42 - rejected because the asm block depends on a register the compiler happens to choose. Left in that state: `fadd [h]` one instruction before the At() `lea` (orig after); 13 double/accumulator/comma/local-pointer forms of the m[13] statement did not move it.
// 2026-11-15 reg sweep (27 compiles, none better than 30 insns): mesh takes esi and the k-loop pointer edx (original: mesh edx, pointer esi). Immune to vc/idx/fc hoists, re-evaluation, pointer/while/do loop forms, mesh outside the loop.
// Tried 2026-10-30 night: 159->43 insns differ (1372/1372 bytes): v0/v1/v2 pointers up front, then `Vec3 e1 = *v1; Vec3 e2 = *v2;`
// (copy-constructed, e1 first), non-volatile h with volatile reads at its later uses and ((volatile float*)m)[12] += h.
// Re-pass 2026-11-01: x/y projection sums for v0/v1 as chained temps in asm order (v0 x,y,z; v1 z,y,x) 43->34 insns; d-dot order, e1/e2 hoisted decls, volatile mesh, m12 forms (20+ variants) did not help.
// 2026-11-12: d-dot fixed by loading ly/lz into locals first (34 -> 30 insns, 40 -> 38 bytes); e1/e2 slot swap variants (6 forms) no help.
// 2026-11-16: hand-written x87 clear loop fixes mesh/cursor registers (30 -> 23 insns, 41 bytes at exact size). C++ loop/node reorder variants were worse.
// Remaining: mesh/verts spill after the vertex-count load in the target, and fadd [h] follows the At() argument lea; an asm call-boundary probe was worse.
// 2026-12-04 (rung 10, ~150 compiles): the hand-written asm clear loop replaced by the plain counted C++ loop (41 -> 38 bytes at exact size; spills now sit after the count load like the original). Left: (1) mesh esi / loop pointer edx, original mesh edx / pointer esi; (2) `fadd [h]` one slot before the At() `lea`.
//   Lead for (1): ANY read of `mesh` inside the triangle-loop BODY (probe: `mesh->vertices[idx[0]]` for v0) gives the original's registers in the clear loop, i.e. the original treats mesh as memory-homed like `this`; the probe itself costs a reload, so the real body use is still unknown. No effect: shared function-scope `p`/`j`, pointer/down-counter/while/end-pointer clear loops, an inline ClearProjected(count | mesh), mesh/verts at function scope, verts defined first or re-assigned, `fc` hoist, do-while / for(;;) / nested-if triangle loops.
//   Lead for (2): h is memory-homed in the original (`fst [h]`, two `fadd [h]`). A real use of h after the At() call (probe) gives exactly that x87 sequence with the natural `m[13] = -(b * m[13]); m[12] += h; m[13] += h;` and no volatile, but puts push/lea three and one slots early. No effect (h stays on the x87 stack): const float& / pointer / by-value or by-reference inline Translate helpers, plain struct/array/union homes, variable reuse (b, t), two-step t/a/b, a double temp; a Vec3 member home works but adds an EH state store.
// 2026-12-05 (asm->inline-helper sweep): CROSS() as X87Cross(&cross.x, &e1.x, &e2.x) without ca/cb/cresult: same 38 bytes / 22 insdiff lines (pointer-home stores reordered only); e1/e2 declaration variants worse. Not kept.
// 2026-12-06 (rung 10, CullSphere/inline-member lever): no 0xb8..0xcc access here. `e1 -= *v0` / `e2 -= *v0` through the inline Vec3::operator-= (either, both) and ca/cb declaration swap: byte-identical 38. Left as before: e1/e2 frame slots swapped (original e1 at ebp-0x58, e2 at -0x64), fadd [h] before the At() lea, mesh esi/edx.
// 2026-12-08 (steering cleanup): `((volatile float*)m)[12] += *(volatile float*)&h` replaced by plain `m[12] += h`: 1372/1372, 38 diff -> 1371/1372, 758 diff (m[12] = m[12]*a + h: 1359, 680). The volatile pair bought 720 diff bytes (it keeps h memory-homed, fadd [h]); restore if the rest ever matches.
// 2026-12-08 (cleanup pass 2, 6 compiles): by-value ShiftXY(m, m13s, h) helper (inlined, same 758), m13 add after At(0) (1382, 665), h computed inline from surf->size, m13 accumulator form (757): the x87 stays `fld st(0)` instead of `fst [h]`; no steering-free form keeps h in memory.
// 2026-12-08 (z3, ~36 compiles, none better than 38): e1/e2 slot swap - e2 declared first (any form), cross declared after e1/e2, ca/cb/cresult declaration orders (3), a named struct holding cross/e2/e1, split `Vec3 e;` + assignment, e1 built by the 3-float ctor: all worse (EH states / size shift). fadd [h] after the At() lea - comma in the argument or this expression, m13 store before/after At, a `ShadowMeshList* list` local at three positions, a forceinline ShiftXY helper (two forms), volatile on the m13 read: same 38 or worse. mesh register - faceCount hoisted, indices read before the clear loop, while-loop latch: worse.
// 2026-12-08 (m6, ~6 compiles, no steering kept): m13 store moved after At(0) makes h memory-homed without volatile (call between def and use) but spills m13Scaled across the call and loads m13 late (worse); a real use of h after At (`if (h < 0) return;` after At, at function end, `(int)h` store, `float hh = h` read at the end) either keeps h on the x87 stack (`fld st(0)`, push/lea hoisted above the m12 fld) or moves h's slot; same 758 as the clean source.
// 2026-12-08 (m6 sweep 2, 15 variants via try_variants, none kept): forceinline helper with const float& h (both rows, or one AddOne per row), non-inlined helper (adds a call, 1375), local struct {x,y} off = {h,h}, h inline-fild'd twice (1373), m12/m13 order and += forms, h declared after/between t,a,b (1374/1369, 633-712 diff but wrong size), h via float[1] / const float& / const float* local: all 756-761 diff (the baseline is 758); h stays in a register in every inlined form.
// 2026-12-08 (structure pass, ~90 compiles, insdiff --norm 35 -> 35 lines, 758 diff bytes unchanged, none kept): original EH map is cross -0x70 (state 0), first-built e -0x58 (state 1), second -0x64 (state 2), i.e. later-declared sits lower than earlier unlike ours; tried cross at mesh/function scope (605/1365 and 797/1368 bytes but 62/53 insns), e2 in an inner block (672/1361), e1+e2 split decl+assign in 4 forms (129-135 insns), ca/cb/cresult at mesh scope, h as CSE of (float)half (3 forms) and h declared after t/a/b (4 positions, 52-56 insns), reorder.py over the prologue and triangle-body statement blocks (no order better than 49 insns).
// 2026-12-09 (iteration 116, rung 2b, ~30 compiles, nothing kept): call fence via a forceinline `float& Cell(m, i)` on the m13 store (alone, with m12, with a later `if (h < 0)` use of h) leaves push/lea above the fadd (the plain reference helper does not fence; the use probe grows the size to 1393); double t/a/b/h/m13Scaled (any subset, accumulated double m12/m13 sums) 1369-1376 bytes, 613-758 diff, h stays on the x87 stack; volatile h alone 1376/598 diff, plus volatile faceCount read in the tri loop condition 1382, mesh->vertices read in the body 1382: none reaches 1372 or beats 758 clean. Left: h memory-homed (`fst [h]`, `fadd [h]`), push/lea after the m13 fadd, mesh edx / pointer esi.
// 2026-12-13 (iteration 132, rung 3b, ~40 compiles, nothing kept): clean source unchanged (1371/1372, 758 diff, insdiff --norm 35). With the old volatile m12 pair it is 1372/38 diff, 20 insdiff lines (left: second `fadd [h]` after the At() lea, mesh edx / clear pointer esi); `m13` as volatile store/read, `v13` temp, `ml` list local: worse. Mesh register: an extra pre-CSE read of mesh (`if (!mesh->faceCount) continue;` after idx) flips it to the original's edx/esi (10 insdiff lines) but adds a test (1380 bytes; `<= 0`, `< 1`, `(unsigned)== 0u`, `0 >=` 1374-1384); `mesh2` alias for faceCount/vertexCount, `ShadowMesh&`, no mesh local (`node->begin[i]->`, 1382), idx declared first, vc hoist, `(int)` count cast, bare `mesh->faceCount;`: no effect or worse. Lead: find a real mesh read that costs no code (it must be counted before CSE); steered variant in scratch/steered_volatile_m12.cpp of that workspace.
// 2026-12-13 (iteration 137, rung 3b, ~45 compiles): natural change kept: `float t = (float)half - kTwo;` (h no longer feeds t) makes h memory-homed like the original (`fst/fadd [h]`, no volatile): 1371/1372, 758 diff, 35 insdiff -> 1372/1372, 38 diff, 22 insdiff (left: push/lea of the At() call sit before the m12 fld instead of between the two stores; mesh esi / clear pointer edx vs original edx/esi). No effect: X87Cross output-first or swapped (stores already match), ca/cb/cresult orders, cross declared later (worse), v2-first (worse), m12/m13 commutes, Cell() fence helper on m12 (same) / m13 (48), m13 first (26), At before m12 or m13 (worse), fc/vc hoists, pointer end clear loop, int i, mesh const/outside.
// 2026-12-13 (iteration 138, rung 3b, ~76 compiles): kept (natural, byte-neutral 38/38): the CROSS() asm macro and its ca/cb/cresult locals replaced by the shared X87Cross(&cross.x, &e1.x, &e2.x), whose right-to-left argument homes give the original's b, a, o store order. e1/e2 slot swap SOLVED as a lever: e1 needs one more counted reference than e2 (probe `if (e1.x == kTwo) return;` after the cross gives the original e1 -0x58 / e2 -0x64 and pointer homes exactly; an extra e2 read does nothing); no code-neutral form found: e1 -= *v0 operator (either side), `e1.x = e1.x - v0->x`, Vec3 e1(*v1), reference/pointer alias, (void)e1, cast argument, both copies before the subtractions (code order follows source). push/lea: lever (k) `*(volatile float*)&m[12] = m[12] + h;` puts push after the m12 store (31 -> 30 insns) but lea stays after the m13 fadd (orig before); both stores volatile, m13 first, volatile h read worse; direct DAT_00509600.m spellings, row pointer/reference, At() after the globals: same or worse. Lever (s) (surf/o/lx/proj/tri/x locals added or removed): no flip anywhere. Mesh register: verts read in the body (1369), do-while tri loop (60), pv alias / ProjVertex& clear loop (48), split mesh decl, k at function scope: same or worse. Steered variant: scratch/steered_k12.cpp.
// 2026-12-13 (iteration 140, rung 3b, ~80 compiles, nothing kept): e1/e2 slots are COUNT-ranked, not live-range: probes after the cross (e1+1 -> original slots; e1+1,e2+1 tie -> ours; e2 read then e1 read -> ours; e1+2,e2+1 -> original; e1+1,e2+2 -> ours), so e1 needs a real counted read. No-code references count 0 (explicit e1.~Vec3(), discarded e1.X(), (void)&e1, const Vec3& alias read, e1 = e1); spellings e1/e2 -= *v0, e = e - v0, e1.Z() getter, += -v0 (same 38); e2/e1 split ctor+assign (1360, reshuffled); `&e1.x - 3` as e2 address (DSE breaks e2); lever (s) 1-8 unused initialised locals at function top / loop body: slots unchanged (38 or 51/52). The tri body has no branch before the e1 code, so lever (o) cannot reach e1. Mesh: (mesh ? mesh : mesh) selects at verts/idx/vertexCount/faceCount, mesh re-assigned, `meshes` list local, node->begin[i] re-read, duplicated faceCount break in both FillTriangle arms (1434): none flips esi/edx. push/lea: comma forms in At()'s argument and this (alone and with lever k), `first` index variable, list reference after m12: same 38 or worse.
// 2026-12-17 (iteration 250, ~45 compiles): KEPT (natural, removes a pun): the typed node `MeshNode* node = obj->meshes.At(0)` with `node->chunks.size()` / `node->chunks[i]` instead of the raw ShadowMeshNodeRaw view: 38 -> 29 differing bytes, insdiff --norm 22 -> 4 lines; mesh edx / clear pointer esi now match the original. Left: `push 0` and `lea ecx` of the At() call sit before the m12 `fld` (original after the m12 store; with the lever-(k) volatile m12 store the push moves right and only lea/fadd [h] order is left, insdiff 2; steering not kept in a NONMATCHING function). No effect on the typed base: At(0) before/after m12/m13/m13Scaled/at function top (worse, 1381-1383), g_scanline/g_pitch before m12/m13 or before the call (705-759), m13 after the call, m13 first (8 lines), node const / const-first / u suffix / i outside the loop (33) / double At(), chunks.size() vs begin?end-begin:0 in the loop (51) or as a count local (1395), int i (1375), h declared after t/a/b (635), m12 temp / `m[12] = m[12] + h`, volatile h reads (m13 read 1376, m12 read 25 bytes / 8 lines), MeshList* local, comma forms (same as plain).
// 2026-12-18 (iteration 271, ~3 compiles, nothing kept): `Vec3 e1; e1 = *v1;` (one more e1 reference, e2 unchanged): slots unchanged (e1 still -0x64), the e1 block's schedule changes, 48 differing. The push 0 / lea of the At() call sit above the m12 store because nothing orders them after it; in the original they follow `fstp m12` as if the m12 store were issued first (cf. the iteration-258 finding: stores through an inlined helper's reference parameter issue first), but no natural helper here is evidenced.
// 2026-12-21 (iteration 284, ~14 compiles): 47 -> 14 differing (1372 B), raw insdiff -/+ lines 52 -> 4, --norm 12 -> 4; x87check
// --sym --resolve --locals 0 regrouped. Kept: (1) the v2 projection as the v0 / v1 accumulator chains (`qe = m[4] * v2->y; qe = m[0] *
// v2->x + qe; ...`, the original loads m[4] * y first; the iteration-279 parenthesised form loaded m[0] * x first; the exact 0x454d10
// spells its row dots as the same chain, src/unk_452b20.cpp): 47 -> 34 alone;
// (2) e1 / e2 -> edge1 / edge2, a name-keyed frame tie between the equally counted edges (u/v, ab/ac, s1/s2, e01/e02, da/db, a1/a2
// keep ours; edge1/edge2 and edgeA/edgeB give the original's -0x58 / -0x64): 47 -> 27 alone, both 14. Not kept: the v2 pairs swapped
// inside the parentheses (identical bytes), the g_origin product operands swapped (`m[2] * m[14]` ...: identical; the original loads
// m[14] / m[13] / m[12] first in .x and m[13] / m[12] in .y / .z, ours the row element: a relocation-masked commutative tie, no bytes).
// Left: `push 0` / `lea ecx` of the At() call above the m[12] fld (original after the m[12] store).
// 2026-12-21 (iteration 285, ~30 compiles): 14 differing unchanged (1372 B, raw insdiff 4). Kept (byte-identical, readability): the
// one-use temp m13Scaled dropped, `m[13] = -(b * m[13]); m[12] += h; m[13] += h;` (VC6 forwards the first m[13] store into the add;
// `m[13] *= -b` and `-m[13] * b` give the same bytes). The push / lea of the At() call stay right after the m[9] store whatever the
// m block looks like: one-expression `-(b * m[13]) + h` is folded to `h - b * m[13]` (fsubr, 1360-1362 B), m12 first (1360), m13 fully
// first (13 differing, fp order moved), the m13 read before m[9] / m[1] (1382-1388), an unrelated global in place of m[13] (push still
// after m[9]: not an m9 -> m13 alias stall), DAT_00509600.m[..] spellings, Row(3).x / .y and a `Vec3&` Row(3) alias, `const float&`
// and `float*` aliases of h, an inline FirstNode(obj) for the At() call, by-reference Shift(x, y, d) / Shift(m, const float& d)
// helpers: all identical. Probe only: the volatile m[12] store puts push after it but lea after the next fadd [h] (9 differing):
// in the original the fadd waits, as if the h load depended on the m[12] store. Left: the push / lea position.
// 2026-12-21 (iteration 286, ~12 compiles): 14 differing unchanged, nothing kept. How h reaches the function: a plain local of this
// function, not a member, global or reference: the original writes it with `fst [ebp-0x10]` straight after the fild of half (half
// itself in obj's dead parameter home [ebp+8]) and reads it only in the two `fadd [ebp-0x10]`; the slot is reused afterwards for the
// triangle counter (`mov [ebp-0x10],0` at 0x4723ac), so h is dead after the m block and not address-taken (callers pass only obj:
// RasteriseObject(lead) / RasteriseObject(casters[i])). Probe: h address-taken through a real call (`ProbeUse(&h)` after the At() call)
// makes every m store a possible alias of h, but push / lea stay right after the m[9] store, so h aliasing is not what holds them
// in the original. No effect (identical 14): m declared before Multiply, `float* const m`, node declared at the top, surf read after
// the call, by-value ShiftXY(float*, dx, dy) inline / __forceinline, Shift(float*, d), ShiftXY(SceneTransform&, dx, dy); h after a / b
// 1380 B / 677. Left: the push / lea position (a scheduler placement no aliasing or helper form reproduces).
// 2026-12-22 (iteration 289, ~16 compiles, 14 unchanged, nothing kept): the At() call: an inline accessor returning through a named
// local (`MeshNode* n = o->meshes.At(0); return n;`, 18: also moves the node reload at the chunk-loop latch) or without it (14);
// node declared at the function top (14); a dead `MeshNode* node = 0;` or a `MeshList* list = &obj->meshes;` between the m[12] and
// m[13] adds (14: the call setup does not follow IL position); const h (14); scale rows as `m = b * m`, `m = m * b`, `m = a * m`,
// `m = m * a` (14 each); `h + m[k]` and `m[13] = m[13] + h` (14). Probe (m[9] scaling dropped): push / lea move to after the m13
// fchs, so the placement is latency-driven fill, not anchored to a statement; the original's fp stream is identical to ours, so
// what differs is an invisible dependence or priority of the fp ops. Probe: g_origin through `const ScenePoint& p =
// DAT_00509600.translation()` re-associates the sums (behaviour difference: not usable).

## ParallelShadow::ProjectMeshes 0x471ab0 (exact since 2026-12-23, iteration 330)

Moved unchanged from the comment above the function.

```
// Center offsets now follow the target's z/y/x store schedule; this improves the candidate to 1763/1788 bytes, 1121 diffs.
// The x87 radius and plane schedules are documented by Evidence ev_378c13001f5c265115cca9d40c27f7d342ab1bd4c7ce252692de74fc458d597c.
// Frame/register scheduling remains different (target: Evidence above).
// Tried 2026-10-30 night: 249->203 insns differ with a second induction pointer into the face sphere (cp = &f->cx, += 8 floats) and an explicit begin()?end()-begin():0 count; the o.x/y/z store order, countdown loop, per-use idx[k], volatile count/idx and count if/else forms did not help; still differs in register allocation (target keeps i in ebp, obj in edi, count in a stack slot) and the o locals sit 4 bytes lower than the target's.
// Re-pass 2026-11-01: 203->201 insns by anchoring the face cursor at &f->cz (target: ebp = f+0x18, centre at cp[-2..0], radius cp[1]); 16 variants (volatile f/cp/count, store orders, decl orders, f re-derived from cp) did not help; f/i/j/count live in stack slots in the target while ours keeps them in regs.
// Pass 2026-11-13: 250 -> 186 insns differ (1782 -> 1770 bytes): ScenePoint operator* in EmitVertex (calls now match), component-wise position copy, count as explicit if/else, i1/i2 re-read from idx, plane-0 sum as one expression; remaining: loop-head spills (target keeps i/count/f in stack slots, obj in edi), slot lea CSE in the inlined EmitVertex, vertexBase load before the branch, tail counter schedule.
// 2026-12-06 (rung 10, CullSphere lever): not applicable: the original touches no 0xb8..0xcc field of `this` or the caster (its spheres are per-face records); not tried.
// original: FUN_00471ab0 (project the caster meshes into the shadow plane)
// 2026-12-06 (rung 10, ~75 compiles): count via the inline ShadowMeshNodeRaw::Size() (begin ? end-begin : 0) gives the original's `mov [slot],ecx; mov edx,[slot]` this-temp in the loop head (1770 -> 1772 bytes, 1093 -> 1083 diffs); `WORD i0 = idx[0]` with v1/v2/remap indices re-read from idx[1]/idx[2] -> 1773 bytes, 1072 diffs. Not helped: size()/for-init/reeval/ref/int count, 36 i0 declaration/cast combos. Left: original keeps count in a memory temp and does not thread the begin==0 arm (ours does, and keeps obj in ebx/list in edi/i in esi vs original edi/esi/ebp); EmitVertex blocks 3x ordering (-299/+298 byte moved blocks); plane-sum operand order for v1/v2 (original `fld [pl.ny-4]*v->x` first).
// 2026-12-06 merge review: NOT adopted. The 1072 state needs `((ShadowMeshNodeRaw*)node)->Size()` (a cast of the typed node to the hand raw view; begin ? end-begin : 0); without that cast the WORD i0 / idx[k] form alone is 1122, worse than 1093. Lead: the original's count helper is the `begin ? end - begin : 0` ternary, not std::vector::size().
// 2026-12-09 (rung 2, ~90 compiles): size 1770 -> 1788 (= original), insdiff --norm 279 -> 227, 1093 -> 1071 differing. `for (i = 0; ...)` (the dead i = 0 store makes the At() argument a literal and gives the original's join before the loop test: count in a slot, no threaded begin==0 exit) + `WORD i0 = idx[0]` with v1/v2/remap slots read from idx[1]/idx[2] + count through the raw node view (as the 2026-12-06 note). Header ShadowMeshNode swaps (own vector class with size()/operator[]/MeshCount) and typed size()/MeshCount() all gave 1797-1811 bytes; count helpers (inline/forceinline/ref/out-param), reversed arms, empty(), raw-all node, literal At(0), z/int zero vars: no gain. Left: register map (original obj edi, list esi, i ebp; ours ebx/edi/esi), the three EmitVertex tails (vertex counters: original loads/increments g_shadowVertexCount and Base separately).
// Merge review 2026-12-09: the `((ShadowMeshNodeRaw*)node)->Size()` cast (1788 = size, insdiff 227) stays rejected as a pun of the typed node; merged the typed ternary `count = node->meshes.begin() ? node->meshes.end() - node->meshes.begin() : 0` with `for (i = 0; ...)` and `WORD i0` / idx[1], idx[2] re-reads: 1785 bytes, insdiff 279 -> 234.
// 2026-12-09 (iteration 120, rung 3b, ~120 compiles): 1785 -> 1791 bytes (orig 1788), insdiff --norm 234 -> 201, 1126 -> 1110 differing. Kept (all natural): face indexed `f = &table->faces[i][j]` instead of f++ (1126 -> 1041; the original keeps f in a slot, cp in ebp), `g_shadowVertexCount++` before `g_shadowVertexOut++` in EmitVertex (234 -> 215), EmitVertex takes the WORD vertex index (`and reg,0xffff` before the remap lookup like the original; 215 -> 201). Not helped: volatile Count/Base/Out (header probes: 1768-1955 bytes, 211-543 insdiff), all 48 spellings of the v0 plane sum (VC6 canonicalises; accumulated `q = a; q = b + q;` gives the original x,y,z order but the x/y operand order inside terms stays swapped, 238), cp declared late / for-init comma / cp from f per iteration, f/cp/idx fully indexed, `count : i` / default-i-then-override / separate zero var (push ebp not reproduced), unsigned/int i0, post-increment Base. Left: loop head (original keeps zero in ebp for At(0), the begin test and the i store; ours pushes literals), plane operand order for x/y terms, counter groups (original reloads the second counter after the first store).
// 2026-12-13 (iteration 134, rung 3b, ~40 compiles, nothing kept): original structure read from its listing: i lives in a slot, count in another (the zero register ebp is only the shared constant), inner loop is f += 0x20 / cp += 8 floats / idx += 3 with nf itself counted down (`dec`/jne) and cp = f+0x18 set after the nf test. Tried: `for (; i < count; ...)` without the i = 0 reset (A: zero in a register for At(0)/count slot like the original, 1781 bytes, 1021 diff but insdiff 211 vs 201, so not kept; with `unsigned z = i; At(z)` 203/1022, steered, in scratch/steered_z_A.cpp), f++/cp += 8 with j or nf counted down (nf>0, nf!=0, cp in for-init, nv/nf/cp declaration orders: 1787 bytes, 1092 diff, insdiff 222-232), count else-arm `: i` / if forms, obj->faceTable read in the loop, int types, all 6 EmitVertex counter orders (201-273). Left: original compares begin against the zero register (`cmp ecx,ebp`; ours `test`), register map (original obj edi, list esi, i slot, nf esi, cp ebp), counter groups.
// 2026-12-14 (iteration 145, rung 3b, ~48 compiles): kept (natural): index stores as `g_shadowIndexOut[0..2] = n0..n2; g_shadowIndexOut += 3;` 1791 -> 1787 bytes (orig 1788), 1110 -> 1095 differing, insdiff --norm 201 -> 203 (size/bytes closer, lines flat). Not kept: `for (; i < count; ...)` zero-register form (1781, 1021 diff, 211 lines; i/zero lands in edi and obj in ebx vs original ebp/edi: zero var out-ranks obj), z/At(0)/ml-pointer/table-first/count if-forms and `!begin ? 0 :` / const / int count / `list` pointer for begin (CSE'd back to edi; original keeps begin in a slot): 1777-1791, no gain; n[3] array and inline `*out++ = EmitVertex()` worse (1804). Left: loop-head register map, begin slot, EmitVertex tails.
// 2026-12-14 (iteration 157, rung 3b, ~40 compiles): kept (natural): face cursor `f++` with `cp = &f->cz` set per face (dn then reads nz/ny through cp like the original and nx through f) and a separate `m` mesh index in the for-init: 1787 -> 1788 bytes (= original), 1095 -> 1041 differing, insdiff --norm 203 -> 228 (bytes/size closer, lines worse: head loop shape gains a jmp). Not helped: plane sums as PlaneDistXYZ/ZYX accumulated helpers (inline: not inlined, 1461; forceinline: 1796, 1091-1094), pl/v as references (identical), nf countdown / end-pointer f loops, cp/f declaration positions (1104-1111), `for (; i < count;)` on this form (1150), while-loop index (1123), EmitVertex counter permutations on this form (1022-1150 bytes, 242-310 lines; Out++/Count/Base order 1023/246). Left: loop-head register map, plane x-term operand order, EmitVertex tails.
// 2026-12-14 merge review: NOT kept: f++ reverses iteration 120's evidence-backed indexed f (the original keeps f in a slot), the second mesh index `m` next to `i` is a slot steer, and insdiff rose 203 -> 228 (size 1788 alone does not justify it). The agent's rename also rewrote the 2026-12-09 history line; restored verbatim.
// 2026-12-15 (iteration 226, ~30 compiles): the caster is a ModelObject now (meshes / triangleCache / boundsA), the nodes MeshNode (chunks), the meshes
// MeshChunk (material->kind1c, count, triangleCount), the vertices SceneVertex and the face table MeshTriangleCache::records (TriangleRecord; normal[3],
// circle.center_radius[2] is the old cz). 1787 bytes / 1095 differing -> 1792 / 1059: `cp` initialised from `table->records[i]` before the loop and the
// face pointer `faces` declared right before it (face/cp declared together after the vertex locals: 1141 / 1099; no `faces` local, the loop re-reading
// `table->records[i][j]`: 1138; records as a raw pointer: same, so the vector is not the cause).
// 2026-12-15 (iteration 242, ~5 compiles, nothing kept): original listing order read again: after the kind1c test it loads
// table->records[i] into a slot BEFORE the count / triangleCount loads, then cp = that + 0x18 after the verts load; i lives in ebp
// (homed in a slot, reloaded at the back edge) and that ebp is also the zero for both At(i) calls, the `begin == 0` arm and the first i store.
// Tried: `faces = table->records[i]` right after the kind1c test and `cp = &faces->circle.center_radius[2]` (the original's load
// order; records[i] is then computed once): 1789 bytes, 1111 differing, insdiff 230 (was 1792 / 1059 / 224); plus `for (; i < count;)`:
// 1779 / 1141 / 240 (i/zero to edi, obj to ebx); `for (; i < count;)` alone on the iteration-226 form: 1782 / 1083 / 240.
// 2026-12-16 (iteration 246, ~9 compiles, nothing kept): read the head listing again: the original's first instruction is `xor ebp,ebp` and the same ebp is `push`ed for both At() calls, compared with `cmp ecx,ebp` (not `test`) for begin, stored as count in the empty arm, compared with `cmp [count],ebp` and stored as the i slot; ebp is only a shared zero (cp reuses it later), obj stays edi / list esi. Tried: begin compared against the zero variable (`begin() == (MeshChunk**)i ? i : size`) gives the original's je/jmp arm shape but folds the zero (1788 bytes, 1085 differing, insdiff 222); separate `unsigned z = 0` with At(z), `: z` arm, `!= (MeshChunk**)z`, `i = z` (1792 / 1059 / 218-220: z is constant-propagated, no register); `unsigned z = i` plus `for (; i < count;)` (1782 / 1082 / 236, i in esi, obj ebx); the first At() result bound to an unused node0 (insdiff 218, a one-use temp, not kept). The zero only stays a register when it is the loop's own i (then it out-ranks obj for edi/ebx); no spelling keeps it a separate register-allocated zero while i is homed in a slot.
// 2026-12-18 (iteration 271, ~30 compiles, nothing kept; slot map read from the listing: frame offsets 0 dn/s/n0, 4 idx (shared with n1), 8 o, 0x14 f (records[i], then the f++ cursor), 0x18 count, 0x1c cp, 0x20 verts, 0x24 i, 0x28 nf countdown, 0x2c table, 0x30 d, 0x34 this, 0x38 chunks begin, 0x3c/0x48/0x54 the three EmitVertex dd, 0x60 operator* temp, 0x6c/0x78/0x84 the normal*0.005 temps; ours differs only in 0x04..0x38). Structural evidence found (each reproduces an original instruction shape): (a) `unsigned count = node->chunks.size();` (VC6's `_First == 0 ? 0 : _Last - _First`) gives the original's jne/jmp arm order, the begin reload `mov ecx,[eax+0x34]` after the count test and the begin home reloaded at the loop head (1791 B / 1084 / raw 335 / norm 229 alone); (b) with it, `TriangleRecord* f = table->records[i];` right after the kind1c test, the face loop `for (j...; j++, f++, idx += 3)` and `float* cp = &f->circle.center_radius[2];` per face give the records[i] slot store after the kind1c test, the cp induction pointer set after the nf guard (`lea reg,[f+..]`), nz / ny read through it and nx through the f slot: 1785 / 1106 / raw 314 / norm 204 (baseline 1792 / 1059 / 314 / 222); left on that form: i / nf / cp take esi / ebp / esi where the original has ebp / esi / ebp (every cp access differs in its modrm byte), our IV is anchored at +0x10 (&f->circle) where the original's is +0x18, the zero register, EmitVertex internals. Not kept (bytes). On (a)+(b): `v0 = verts + idx[0]` 1788 (= original size) / 1061 / raw 378 (drops the original's `mov eax,edx; and eax,0xffff` WORD conversion: a coincidence, not the original's shape); EmitVertex(unsigned vi) 1784 / 1064; i0 at mesh scope identical; `for (; i < count;)` 1790 / 1145 (threads the empty arm again); At(0) literals with a for-scoped i 1803 / 1129; nf/nv declaration swap identical; nf counted down (`for (; nf != 0; nf--, ...)`) 1803 / 1128; cp as a second cursor declared before the loop (`cp += 8`) 1782 / 1126; no cp, `f->circle.center_radius[k]` reads 1761 / 1109 (f gets a register). On the baseline: `*g_shadowIndexOut++ = n0..n2` (the original's three `add eax,2` stores) 1796 / 1087, and with (a)+(b) 1807 / 1132; `*slot = n = (WORD)g_shadowVertexBase` identical; `if (*slot == 0xffff) ... return *slot;` 1811 / 1151; __forceinline EmitVertex identical; f++ with cp per face on the begin ternary 1780 / 1119.
// 2026-12-20 (iteration 278, ~4 compiles): kept (behaviour fix), 1792 / 1059 -> 1788 / 1080 (the original's size), raw insdiff 314 -> 324:
// with relocations resolved the original computes dn as (z + y) + x and the v0 plane test as (x + y) + z, as written; VC6 had
// re-associated ours to (x + z) + y and (z + y) + x. Parentheses keep the written association (see Prepare's 2026-12-20 line). The
// v1 / v2 tests and the squared length already matched. dn alone: 1788 / 1082; v0 alone: 1792 / 1064.
// 2026-12-22 (iteration 312): the record pointer f steps with j and is read once per mesh right after the kind1c test, its circle by reference
// (no cp cursor, no faces base), idx[0] is read at both uses (no i0 local: the original masks the zero-extended value once per use) and the
// planes are named by index (no pl local). 1787 -> 1794 bytes (original 1788), raw insdiff -/+ 319 -> 293 lines. Previous lines: commit 8b843699. Traced by count: the x-term operand
// orders of the three plane tests follow the number of the function's own symbols mod 8 (checked with 0 to 15 dummy locals). Left: the
// original keeps i (and the zero of both At calls) in ebp from the entry on, ours starts i at the loop in esi; the second record pointer
// is anchored at circle.center.z (+0x18), ours at center.y (+0x14); the idx / n0..n2 registers of the three EmitVertex blocks.
// 2026-12-23 (iteration 320, about 110 variants): 1794 -> 1788 bytes (= original), 1123 -> 1037 differing positionally; raw insdiff -/+
// 149/144 -> 148/143. Parts, instructions/bytes original vs before: loop head 33/114 : 33/117, mesh head 33/111 : 34/112, face filter 79/300 :
// 79/308 (the 8 bytes were `[reg+0x23x]` light reads: now the named reference), planes equal, emit v0 84/319 : 82/315, v1 82/315 : 80/308,
// v2 80/298 : 80/308, tail 31/124 : 29/119. Open: the zero / i register (constant-zero web priority -51, so 0 is pushed as an
// immediate; original keeps 0 and i in ebp, obj edi, list esi), cp anchored at center.y (+0x14) against center.z (+0x18), idx / n0..n2
// registers and `*out++` (three `add eax,2`) in the tail (that spelling alone costs 22 bytes). Tried, not kept: `for (; i < count;)`
// (i to esi, obj ebx), obj->meshes.At(i) in the loop (calls At in the loop), DotFromZ for dn / d, SquaredLength, k < 3 + break
// instead of the goto (33 to 48 bytes larger), `light` at function top (pointer hoisted, unlike the original).
// 2026-12-23 (iteration 326): 1037 -> 597 differing (1788 -> 1785 B against 1788), raw insdiff 291 -> 170 lines. Previous lines: commit
// 287a887f. Read from the listing: vertex and triangle counts are zero-extended into registers before the 0x4000 test (`nv` local); three
// `add eax, 2` after the emissions (`*g_shadowIndexOut++`, also in the 1.00 counterpart 0x46bdf0). Traced: the triangle pointer's step
// variable sits at +0x18 when the radius is read from f first and the centre through a reference after it (induction-variable merge
// 0x10746a2f); `*slot = n` gave an alias edge to the load of src->position.x, a direct g_shadowRemap[vi] store does not; the u / v sums as
// one expression make EmitVertex small enough that the third copy still inlines Vec3::operator-= (budget 53 nodes, 54 needed before).
// Loop head: nf gets its register before idx only if idx's colouring priority (round 2) is below nf's 156; the separate `return index`
// gives 132 and the original's head registers. Found by trying: which of the return / type spellings of EmitVertex meets that (48 forms).
// Not kept: one exit (`n = index;` as the last statement of the block): emissions, index tail and frame slots exact, raw insdiff 161, but
// idx ties at 156, the head registers move and the size is 1791 (1129 differing). `if (n != 0xffff) return n;`: 556 differing, but je + jmp
// where the original has one jne. Left: both at once, i.e. one exit with idx at 155 or less; n1 in ebp (original: stack slot 0x14); the
// operand order of the plane tests, which moves with the number of symbols (dummy locals in front of them, diagnosis only, permute it
// with period 8; six term orders, pointer / reference / helper forms never gave the original's; a uniform unparenthesised form also
// changes the first test's rounding order).
// 2026-12-23 (iteration 327, about 58 variants, nothing kept): 597 differing, unchanged. Traced on the one-exit form of EmitVertex
// (iteration 326): nf's priority is 6 * n(block 8) + 2 * n(9) + 2 * n(10), doubled, = 156 (n = register webs of the block: 8, 9, 6); idx
// ties at 156 and wins by its later definition. One more web in a face-loop block where idx is only live gives 152. Found by trying: the
// light test as `*(int*)&dn >= 0` adds that web (dn loaded): idx 152, the original's head registers, 51 resolved diff lines against 148,
// but 1786 B / 995 differing, and the original has `test [dn], 0x80000000`, so another value has to be the missing web.
// Plane tests, computed on that form: bases of nx / ny / nz are the shared expressions 1453 / 1392 / 1449, v0..v2 the symbols 29..31. nx is
// loaded first in all three x terms only if its number mod 4 is 2 with v0 mod 8 in 0..1, or 3 with v0 mod 8 in 0..3 (now 1 and 5), while ny
// and nz keep 0 and 1. Six dummy locals before v0 move v0 (195) but not the bases: symbols alone cannot do it, the test needs 1 or 2 more
// shared expressions between nz's base and nx's.
// 2026-12-23 (iteration 329, 59 variants; source unchanged, 597 differing, because the one-use helper is for exact functions only).
// Leads: analysis/leads/projectmeshes_329_outside_shadow.patch (1788 B, 50 differing, x87check 0 of 22) and projectmeshes_329_12bytes.patch
// (1788 B, 12 differing). Both: the one-exit EmitVertex, and the plane loop as one helper that takes the three positions,
// `OutsideShadow(a, b, c)` with `const ShadowPlane& plane`; both functions __forceinline (plain inline: the budget refuses calls, 1515 B).
// Traced: idx then has priority 152 against nf's 156 (156 before), the original's head registers. x terms: v0 has to be 3 symbols later;
// references that are read several times give them (first patch: the face record, sphere, centre; second: normal, circle, centre).
// Left in the first: y term of the first test (v0->y's base number mod 4 must be above ny's; now 828 and 1441, 0 and 1) and the operand order
// of the position += in copies 1 and 3. Left in the second: the same y term, `normal` moves the light row's bases by one (dn reads y
// before z), and the step variable is at +0x14 instead of +0x18.
// 2026-12-23 (iteration 329, merge review): best lead analysis/leads/projectmeshes_329_one_hunk.patch: 1788 B, 12 differing in ONE place. The three plane
// tests as one PlaneDistance(plane, p) and all sums in z, y, x order, without the references. Left: operand order of the first plane test only.
// 2026-12-23 (iteration 330): code unchanged (597). Correction to the 329 leads: the original's first plane test is (x + y) + z, the leads
// compute (z + y) + x there (a real rounding difference, 1 of 22 float events); tests 2 and 3 are (z + y) + x. With test 1 written out as
// (x + y) + z and `const ShadowPlane* planes = g_shadowPlanes;` ahead of v0 (analysis/leads/projectmeshes_330_x_first.patch, 24 lines) v0's number
// is right and one shared expression fewer (mod 4) is needed ahead of it. Computed, not compiled: `d` as one sum instead of three steps
// removes one (projectmeshes_330_predicted_not_compiled.patch).
```

## ParallelShadow::Prepare 0x470940 (exact since 2026-12-23, iteration 332)

Moved unchanged from the comment above the function.

```
// 2026-11-18: plain-copy float-local subset search (all 64 subsets of the 6 scalars each for plane0 sum, s1 chain, first dot; plane0 also 6 term orders x 10 subsets): no subset beats baseline 388 (best 387 for s1 cx copy, hunk shape unchanged); fld/fmul roles do not flip for these sites. Source unchanged.
// The sphere-centre and corner transforms are the X87Xform asm helper and the light basis uses inline-asm cross (437 -> 394 differing instructions).
// 3490 vs 3336 bytes. Same calls, constants, EH states and data flow; the frame differs: the original keeps c at ebp-0x18
// (ours -0x28), and its inlined point*matrix transforms and cross product keep their pointer arguments in stack temps
// with the three outputs interleaved; every inline form tried (member, free, Vec3 ctor) is optimised harder.
// Tried 2026-10-30 night: swapped dot-product operand order (inline and via helper, VC6 emits the same x87 order), Vec3 c at function top / after fwd / per-arm copy-init / per-arm assign / per-section block scope / extra dummy Vec3 / explicit named operator* temp; the original has c at ebp-0x18 and the operator* return temp at ebp-0x24 (ours reversed) and block-scoped c fixes the slot but moves the temp to ebp-0x5c, drops c's stores and grows the function to 3520 bytes.
// Tried 2026-11-01 re-pass: audited every float sum against the original fadd order; the plane-offset sum 0x50950c was emitted z,y,x (original x,z,y) and the three dot tests are now chained temps in the original z,y,x association; remaining sum diffs are fld/fmul operand order only (a local copy of the dir field hoists the load, volatile reorders the whole run); frame/slot differences unchanged (3537 vs 3336 bytes).
// 2026-11-13 pass: 260 -> 122 insns differ (3374 -> 3335 vs 3336 bytes): corners' d built per component, 'half' as ScenePoint operator+ (0x419f00), scale calls via ScenePoint (0x40b0c0), sprite colour as a 16-byte Quad4 struct copy, plane-0 sum single expression, 680 centre stores moved before the 640 inverse chain; remaining: corner stores (original loads each lo/hi once and copies registers), x87 fld operand order in plane sums, tail interleave of matrix/const/sprite stores, prologue push edi.
// 2026-11-13 round 2: 122 -> 40 insns differ (3336 = original size): corner stores chained per component pair, hi copy after the plane-2 sum, `d2 <= r*r` compare (fcompp), light row 1 copied through a float pointer, 640/680 constants/centre stores re-slotted, mesh-> stores direct; remaining: fld operand order in plane sums/first dot, prologue push edi / epilogue pop esi placement, tail chain interleave (centre stores vs 640.m[12]).
// 2026-11-14 round 11: 40 -> 36 insns differ: tail statement order after the cross asm searched by hill climbing (all stores independent, the scheduler only sees ties); 680/640 constants hoisted among the copies. Remaining: fld operand order in the three plane sums and first dot (commutative operand swaps and parens change nothing), prologue push edi / epilogue pop placement, 640.m[12] chain start.
// 2026-11-16 operand-order study (study/FINDINGS.md): plane-1 sum as a z,y,x statement chain 36 -> 34 insns differ; fld-vs-memory operand order of the plane sums / first dot is a VC6 tie-break that no source form moved.
// Prepares the shadow plane for the frame: clip planes from the camera, the light-space matrices and the casters' volume.
// original: FUN_00470940
// 2026-12-05 (rung 10, dead-log pass): DEBUG_LOG("numpolys: %i", g_shadowTriangleCount) before the triangle-count test (1.00 position): no byte changes (3336/388), not kept.
// 2026-12-05 (asm->inline-helper sweep): the light-basis cross block (offset DAT_00509680 operands, immediates in the original) as X87Cross: 3346 bytes, insdiff 78 -> 120 (a helper loads its pointers from stack homes); dropping the leading empty `__asm { }` is byte-identical. Neither kept.
// 2026-12-06 (rung 10, CullSphere lever): not applicable: the only 0xb8..0xc4 accesses are READS of a caster's sphere (o->center/o->radius) and camera->radius, which a typed CullSphere would compile identically; no store group to move. Not tried further.
// 2026-12-09 (rung 1, ~50 compiles): 388 unchanged. Calls 0x4b5540 is only a name (ViewMat::Multiply vs Mat4Local::Multiply, same address). x-term fld order (c.x*N.x, dir.x*fwd->x) is insensitive to operand/sum order, parens, += vs =, Dot() helper, local copies (cx copy 387), Vec3& / pointer aliases, float-array reads; early return, declaration order of fwd/dir (417 worse), 0.5f/ and 1.01f statement order, flag-op spellings: no change.
// 2026-12-13 (iteration 124, rung 3b, ~40 compiles): 388 unchanged. Tried: all 12 term-order/operand-order forms of the plane-0 sum (identical output, canonicalised), float and double accumulator chains for plane 0 (412), const float* row pointer for dir (388), double dt (421), Dot() (404), fwd/dir as camera->forward/LightRow(2) direct (1703/547), const Vec3 refs, up/right declared with fwd (396), operand order of the up/right dot chains, hoisted camera->right pointer (388/433), tail statement swaps of 0x509540/0x509550 and 0x5096d4/d8 (388), DAT_00509500 = *fwd copy (1856), c stores before the 0x509500 stores (410). Left: push edi/pop esi placement, fld operand order in 4 sums, centre-transform arg interleave, tail chain interleave.
// 2026-12-13 (iteration 125, rung 3b, ~60 compiles): 388 unchanged. Tried operand-rank respellings of every x-term base: fwd as Vec3& / camera->forward.x / LightRow(2).x in the first dot, dir via local pointer (404), c as Vec3&/Vec3* (388, reference chain 457/3339), DAT_00509500/10 as Vec3&/Vec3*/n0 pointer for the sum and for the arm stores (388-396, 3339 for refs), plane-0 as float/double chains in x,z,y / z,x,y / y,z,x order (412; (double)c.x first term 396), x-term as c.x*N.x, N.x*c.x, *(&N.x), *(float*)&c, (&c)->x (all 388), Multiply arg via right/local pointer and t14 temp (388), fwd/dir declared at function top (1752 / 395). Orig loads c.x before N.x (local first) and dir.x before fwd->x; ours is the reverse and no base spelling flips it (offset-0 operands tie-break the other way). Left: fld operand order in 4 sums, push edi/pop esi placement, centre-transform arg interleave, tail chain interleave.
// 2026-12-13 (iteration 131, rung 3b, ~330 compiles): 388 unchanged. Lever (n) generator over the four sites (first dot, plane-0/1/2 sums) x 6 term orders x {one expression, `s=a; s+=b`, `s=b+s`} x x-term operand swap / all-term swap: every form gives 388 (best) or worse (389-412); operand swaps are canonicalised away. Also product temps first, double accumulators, `s=c.x*N.x; s+=z; s+=y` and two-term-then-x chains (q*: 390-1729). Left: fld operand order in 4 sums, push edi/pop esi, centre-transform arg interleave, tail chain interleave.
// 2026-12-13 (iteration 143, rung 3b, ~35 compiles): 388 unchanged (insdiff --norm 60 lines). Lever (s): 1..8 initialised dummy int locals at the function top and before each of the three plane sections: 60-64 lines, never fewer, no x87 order flipped. Left: fld operand order in 4 sums, push edi/pop esi, centre-transform arg interleave, tail chain interleave.
// 2026-12-14 (iteration 152, rung 3b, ~45 compiles): 388 unchanged (insdiff --norm 60 lines). Plane-0 sum: orig loads x,z,y terms local-first (ours z,y,x global-first, independent of written order); tried x,z,y chains/float+double accumulators/(a+b)+c, static Dot helpers (x,z,y and z,y,x; both arg orders; pointer form), sum duplicated in both arms (VC6 re-merges: 388), c as ScenePoint (388; init/assign/operator+ forms 390-1753), c via float* view (388), N/c copied into locals (446-449), fwd/up/right/dir hoisted above `flags |= 1` or the ready test to move push edi (1752, size 3333). Left: fld operand order in 4 sums, push edi/pop esi placement, centre-transform arg interleave, tail chain interleave.
// 2026-12-17 (iteration 256, math-level sweep): fabsf at the four fabs sites 404 -> 719 (size 3328), fabsf at the (float)fabs pair 756, at the compare pair 759; not kept.
// 2026-12-18 (iteration 271): the leading empty `__asm { }` statement (byte-identical without it, see the 2026-12-05 line) is gone; previous text: da8e196.
// 2026-12-18 (iteration 271, ~12 compiles, 404 unchanged, raw insdiff 76): (1) the fourth parameter is the lead caster, not a camera: Car::UpdateShadowTarget passes `target` = v->body / v->caster (src/unk_469630.cpp), and it is handed on to RenderToTexture / RasteriseSoftware as their ModelObject* lead. Prototype (header include/unk_46fdf0.h edited in a scratch run, then restored: not this agent's file): `ModelObject* lead` with a file-local `WorldRow(node, row)` accessor (the shape of Camera::Right / Up / Forward) for the three world rows, `lead->world` for the 0x5095c0 copy, X87Xform and Multiply, and RenderToTexture(lead) / RasteriseSoftware(lead) without the `(ModelObject*)camera` cast: byte-identical (404, raw 76); lead for the header owner. (2) push edi / pop esi: the register usage is identical to the original's (same esi / edi lines), only the save nesting differs (original edi outer, pushed before the ready `je`, esi inner, popped after the roots loop; ours esi outer, both after the `je`), and that one-byte shift is most of the 404. Not moved by `if (!ready) return;` (identical) or whole-Vec3 `c = camera->position;` in the six arms (406, raw 80, push placement unchanged), nor by one function-scope `int i` shared by the casters, corners and roots loops (the BuildColourLuts shape; `int i;` or `int i = 0;` with the casters loop continuing from it: identical, VC6 splits the webs).
// 2026-12-19 (iteration 272): the fourth parameter is the lead caster `ModelObject* lead` (was `Camera* camera`): Car::DrawCar passes the car body
// or its caster copy and the body hands it on to RenderToTexture / RasteriseSoftware (no `(ModelObject*)camera` cast left). Its rows are read
// through WorldRow (the shape of Camera::Right / Up / Forward), its world matrix as lead->world; the retyped signature and body (every
// `camera->` line) are in the previous text: 3ac94a9.
// 2026-12-20 (iteration 278, ~45 compiles): kept, 404 -> 199 differing (3336 B), raw insdiff 76 -> 98, and seven float sums now computed
// in the original's association. (1) The edi / esi save nesting: the tail is `if (g_shadowTriangleCount == 0) return;` instead of an
// `if (g_shadowTriangleCount != 0) { ... }` block. The early return reaches the function exit, so VC6 saves edi (used up to the end) in the
// entry block before the ready test and restores esi (used up to the roots loop) right after the loop, as the original: 404 -> 115, raw 62.
// Found by the shape: the original's !ready branch joins before `pop edi`, i.e. edi's save region is the whole function.
// (2) Behaviour fix: insdiff and match.py mask relocated operands, so sums of globals compare equal whatever their order. Resolving
// the relocations (objdump of the exe and of the object, scratch script) shows the original computes plane 0 (0x50950c) and the six
// translation sums -(t . row) as (x + z) + y, while VC6 re-associated our unparenthesised `x + z + y` chains to (z + y) + x (a
// different rounding). Explicit parentheses `(a + b) + c` keep the written association (VC6 respects them); only the operand order
// inside the first pair is left (z first, original x first: value-identical). Cost in bytes (scheduling of the tail and of the corners
// init): 115 -> 197. (3) Tail rewritten row by row with the zero column chained `m[3] = m[7] = m[11] = 0` (stores m[11], m[7], m[3] as
// the original does in both blocks): every integer store of the tail is now in the original's order; 197 -> 199 bytes, but resolved
// listing diff 209 -> 167 lines. The asm's own store order as source order: 227. Not kept: the translation sums through a statement
// chain (`float s0 = x; s0 += z; s0 += y;`: x first as the original, one-use temp), a RowDot(const Vec3&, const float*) helper
// (identical / raw 108), `y + (x + z)` / `(z + x) + y` (same as the kept form), an early return after RenderToTexture (3356 B).
// Left: the first-pair operand order in the sums, the fstp placement of the three tail sums (each one or two stores early), the
// Multiply argument interleave and the corners init schedule (moved by the block-1 parentheses), the sprite colour fstp placement.
// 2026-12-20 (iteration 281, 1 compile): the lead's rows as `&lead->world.Row(n)` (were `&WorldRow(lead, n)`, the retired file-local
// helper above) and the light matrix's up row as `DAT_00509680.Row(1) = -DAT_00509560;` (was `*(Vec3*)&DAT_00509680.m[4] = ...`;
// previous text: commit 6c4453f): bytes identical (3336 / 199).
// 2026-12-21 (iteration 284, ~7 compiles, 199 unchanged, raw 98): ehcheck: frame and EH states equal the original's (no hint);
// x87check --sym --resolve --locals 0 differing events. The left hunks are relocation-masked operand-order ties (the x terms of the
// first dot and the plane sums: the original loads the local / row operand first, ours the global; the tail translation sums: the
// original's x pair centre-first and z / y terms row-first, ours centre-first throughout) and their schedule fallout (Multiply
// argument interleave, tail fstp placement). The RasteriseObject levers of this iteration (accumulator chains in the original's load
// order, name-keyed slot ties) do not apply: the frame already matches and the tied sums are already the original's trees. The
// operand-order ties are not name-keyed: c renamed p / pos / centre / origin / anchor / q gives identical bytes (199, raw 98).
// 2026-12-22 (iteration 307): the six dot products through one helper (they had five different spellings); 288 helper forms compiled, 124 -> 120 insdiff lines.
// Traced: with both operands in memory the load order is the operand sort alone, by base symbol number; the first test needs dir's key above
// fwd's, the other two up's and right's above dir's. No declaration order of c / dir / fwd / up / right does that. Previous lines: commit 4c674075.
// 2026-12-22 (iteration 312): the light rows and lead->position are copied as whole vectors (were x / y / z stores): 3336 B, 199
// differing unchanged, raw insdiff 98 -> 96. Previous lines: commit 8b843699.
// 2026-12-23 (iteration 317): 199 -> 167 differing (3336 B), x87check 1 -> 0 differing events. Behaviour fix: since iteration 307 plane 0
// (0x50950c) went through DotFromZ, i.e. (z + y) + x, against the original's (x + z) + y. Plane 0 and both sets of translation sums
// now go through DotXZY. Not kept (lead): DotXZY for plane 0 and the first translation only, the second written out as before: 144
// differing. 1..32 dummy locals and helper body / argument orders do not lower it further. Left: the load order of the first dot, the
// plane-1 z term and the tail sums, and the schedule of the tail.
// 2026-12-23 (iteration 320): 167 / 3336 B, raw insdiff -/+ 42 / 42, unchanged. The 144 lead was rejected: the resolved original sums
// both sets of translations as (x + z) + y with the same loads, so nothing in it tells the second set apart from the first. Tried,
// all worse: casters[i] without `p`, no `r` / `dir` / `r1` / `fwd` local, DotFromZ(d, d) for the length, d through operator-=. No `n`
// local: identical bytes (not changed).
// 2026-12-23 (iteration 326): unchanged, 167 / 3336 B, raw insdiff 84. Tried on the tail: SetInverseOf for the written-out copies (a call,
// 3218 B, 401), Row(3) as the sums' second argument or as the centre's target, the DotXZY arguments swapped (167 each), the sums before the
// matrix copies (166, raw 84: the same hunks, not kept), m[15] before the sums (172).
// 2026-12-23 (iteration 327, about 56 variants, nothing kept): 167 differing, unchanged. Traced (operand keys, scheduler windows): the
// differences are operand orders, the rest follows from them. (1) Light tests, x: the number of `dir` mod 8 has to be above `fwd`'s and
// below `up`'s and `right`'s (now 9, 10, 15, 20); third test, z: one more shared expression between the second and third test. (2) Plane 1,
// z: 2 or 3 more global symbols numbered before DAT_00509518 (now 638, c.z 1064). (3) Matrix sums: the 81-entry window that starts at
// 0x470d24 holds one entry fewer in the original, the x87 copy of a parenthesised pair. Inferred, not proved: the sums are the plain
// unparenthesised Dot() and VC6 orders the terms x, z, y by their product keys. With today's numbers Dot() everywhere gives z, y, x (140
// differing, but other rounding), so it is not kept.
// 2026-12-23 (iteration 329, about 75 variants, over the limit of 60; source unchanged, 167 differing). Traced: the first set calls
// SetInverseOf (0x472c90), the tail has it expanded with the zeros forwarded. One helper used at both places, `SetInverse(out, m)` =
// `out.SetInverseOf(m)` plus the three translation sums, gives exactly that when SetInverseOf is an inline member: the first site's budget
// share refuses it (cost 274), the second one's expands it. With whole-Vec3 rows and the caster loop reading the sphere centre through a
// reference, all operand orders and the association of both sets of sums are the original's (161 differing / 3336 B, resolved listing
// 114 -> 92 lines). Lead: analysis/leads/prepare_329_setinverse.patch; not kept, it needs SetInverseOf inline in include/scene_object.h
// and Vec3 rows in the matrix (raw casts in the patch). RasteriseObject then grows to 1539 B and has to refuse the call.
// Left on that form: (1) light tests: numbers of dir / right; (2) plane 0, y / z: with g_shadowPlanes[] as the only name at least 3 fewer
// globals numbered before it, with three separate objects 4 or 5 fewer; (3) the scheduler window of both sets of sums.
// 2026-12-23 (iteration 330): code unchanged (167). Lead: analysis/leads/prepare_330_17bytes.patch, 17 differing / 3336 B, 0 of 54 float events
// differ: one SetInverse(out, m) for Prepare's two inverses and RasteriseObject's (exact there; g_origin 0x5095b0 is row 3 of DAT_00509580), the
// sums as one unparenthesised z + y + x helper (__forceinline) that VC6 regroups to (x + z) + y here and (z + y) + x there, SetInverseOf inline.
// Not kept: it needs raw casts, `*(Vec3*)&m[i * 4] = ...` for the first four row copies. With Row(i) or constant-row accessors (Right() ..
// Position(), measured) the same sums come out as (z + y) + x, five real rounding differences that the masked listing hides.
// So the original's matrix probably has direct Vec3 row members (not tested; every user of SceneTransform::m[] is concerned).
// Left on the lead: operand orders only, light test 1 x, light test 3 z, plane 0 z and y.
// 2026-12-23 (iteration 331): 167 -> 15 differing (3336 B), x87check 0 of 54. The lead of iteration 330 on typed rows: DAT_00509680.right / up /
// forward / position (MatrixRow members of SceneTransform). Traced: a row named as a member is numbered with Prepare's own symbols (m[12]: 539),
// the same row through any inline accessor (Row(i), a SetRow helper) only after them (1210), and that number decides the sum's grouping. So no
// accessor can replace the member. Plane 0, z / y: fewer globals have to be named before it (computed: 4 or 5 fewer). SetAffineColumn for both last
// columns and DAT_00509570 as a whole vector together give the original's order; either one alone changes nothing. The three axes and dir are const
// references (same bytes as the pointers, no ScenePoint casts). Previous lines: commit 76852f8d.
// Left, operand order only: (1) light test 1, x: the original loads dir first. dir's symbol number mod 8 has to be above fwd's and below up's and
// right's while fwd is numbered after dir: exactly 6 more symbols between dir (9) and fwd (10); confirmed with 6 dummy locals. Vectors declared
// there do it, but the original's unwind states exclude them. (2) light test 3, z: one more shared expression between up->z (1334) and right->z
// (1419), none before. Tried in grids: 280 forms of the three sections, 80 of one
// helper for them (far worse), 72 without the locals: none meets both.
```

## 0x4701b0 BuildColourLuts: BuildLut (resolved in iteration 358)

Moved from src/parallel_shadow.cpp on 2026-12-25 (iteration 358); the three loops are written out now.

```cpp
// One colour table: the light-falloff curve of one channel (`dim` = 0.9 * channel) sampled at i / 255, zero beyond
// 1 - channel; a black channel clears the table.
// fakematch: `c` and `i` are the caller's locals passed by reference: the original keeps one channel
// copy and one loop counter for all three tables (function-scope variables, most likely three written-out loops),
// while `limit` is local to each loop.
static __forceinline void BuildLut(BYTE* lut, const float& channel, float dim, float& c, int& i)
{
    float limit;
    c = channel;
    if (channel == 0.0f) {
        memset(lut, 0, 256);
        return;
    }
    limit = 1.0f - channel;
    for (i = 0; i < 256; i++) {
        float f = (float)i * (1.0f / 255.0f);
        if (f > limit)
            lut[i] = 0;
        else
            lut[i] = (BYTE)FloatToInt((dim / (f + c) - dim) * 255.0f);
    }
}
```

Moved from the source on 2026-12-25 (iteration 361); unused helpers, no caller left.

```cpp
inline void CrossInto(const Vec3* a, const Vec3* b, Vec3* out)
{
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}
inline float Dot(const Vec3& a, const Vec3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
            edge1.x -= v0->x;
            edge1.y -= v0->y;
            edge1.z -= v0->z;
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline float PlaneDistance(const FrustumPlane& plane, const Vec3& p)
```

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x470940: "numpolys: %i"

Prepare 0x470940 with its log: without `right` 23 bytes differ, without `centre` 9, with `Vec3 d = g_shadowCentre - ...` 208; the tags stay.

## Notes moved from the source (2027-01-01)

ParallelShadow::ParallelShadow 0x4703c0

The arrays are assigned and read through this->mesh (not the local from new Mesh): VC6 then reloads
mesh->vertices after the second operator new instead of forwarding the stored pointer. The loop keeps one vertex
pointer v that is reassigned from mesh->vertices inside the body, with offset-first address sums.

SceneTransform::SetInverseOf 0x472c90

SetInverseOf is inline: the original expands it in the tail of Prepare and calls it at the other two places, and its copy at 0x472c90 stands after this
file's initialiser pair (0x472c60 / 0x472c80), where the linker puts the inline functions of a file.
The inline definition is in include/parallel_shadow.h: it stands behind the guard, so a header of the precompiled part held it.

ParallelShadow::Prepare 0x470940

Sets up the shadow volume of a caster for this frame: the three box sides that face the light, the light-space matrices and extents, and the side planes.
What makes it match: with the rows read directly, the two arguments of a light test are the last number of one symbol block and the first of the next,
which is the original's order of tests 1 and 2 with nothing declared. Test 3 needs the light row numbered after the caster's row: only `right` is named.
Plane 0, x before z, needs number(c.z) + 2 * number(g_shadowPlanes[0].normal.z) >= 2048; the numbers come in blocks of 32 in the order the pools run out.
fakematch: 2026-12-23 (iteration 332): what repairs (3) was found by a grid of 256 readable forms: the caster loop reads
casters[i] without a local. The six names are a computed set, not evidence of the authors' declarations.

ParallelShadow::Prepare 0x470940 (centre)

fakematch: 2026-12-25 (iteration 363, untagged until now): a second name for g_shadowCentre; without it 8 bytes differ (1 if the caster loop also has a local for casters[i]: the x product of plane 1; 2026-12-28, iteration 364), with `d -= o->ownBounds.center` 3371 bytes instead of 3336.

ParallelShadow::ProjectMeshes 0x471ab0

The light row is named once per face: the original takes its address one time (`lea ecx,[this+0x230]` after the first product),
reads dn and d through ecx and passes it to the operator*.

ParallelShadow::RasteriseObject 0x4721b0

Projects the triangles of a caster's meshes that face the light into the shadow plane (16.16 fixed point) and
fills them into the locked shadow surface.
The translation of g_shadowLightToObject is minus the translation row dotted with each rotation row through the inline DotZYX, and the scale / shift
block names the matrix entries directly (g_shadowObjectToLight.m[k]). By the operand-order rule (NOTES) the entries reached only through the inline
helper rank above the directly named ones, which gives the original's loads of that translation (translation first, m[6] / m[10]
before m[14]); written out with `float* m` the sums load the row element first (with the helper too: other orders). The
same IL also moves the At() call's `push 0` / `lea ecx` to the original's place after the m[12] store: VC6 schedules
in fixed-size windows counted from the function start (probes: 82-84 instructions before the push in every variant,
the original 89), and the inline dots take fewer window units than the written-out sums.

ParallelShadow::RasteriseObject 0x4721b0 (edges)

The two edges have equal reference counts, and VC6 breaks that frame-slot tie by the names (as Sky::Update's sun / wide / high):
edge1 / edge2 (and edgeA / edgeB) give the original's e1 -0x58 / e2 -0x64.

## 2027-01-01: fakematch tags looked at again

0x470940: 3160 searched and about 3450 written forms without the second name for g_shadowCentre, none exact. The closest keep 2 differing bytes (the x and y
products of a plane's distance): with a name for the object's centre instead, or with a local for `casters[i]`.

0x471ab0: 3360 searched and 800 written forms, none exact. With Vec3::Dot for the light, SquaredLength() and PlaneDistance() for all three vertices 12 bytes
differ, in the best searched form 9.

## 2027-01-01: two long searches, nothing replaced

0x470940: 5388 and 10546 texts without names for the light row and the shadow centre. With `FrustumPlane& plane = g_shadowPlanes[i];` in the arms of the
first side the nearest keep 2 differing bytes.

0x471ab0: 16,000 texts without `origin`. With Vec3::Dot for the three planes (`g_shadowPlanes[k].normal.Dot(v0->position) - g_shadowPlanes[k].d > 0.0f`, the
same for v1 and v2) and SquaredLength() 4 bytes differ at 0x246: the two operands of the x product of the first vertex. The helpers EmitVertex and PlaneDistance in
other spellings do not change them.

## 2027-01-01: the number of locals tried, nothing replaced

The operand order of a product follows the number of its pointer or reference local, so ordinary locals were added and taken away.

0x470940: without `centre` one more local (`casters[i]`, the object's centre or bounds, the light row, or the number of roots) leaves 2 bytes at 0x155: the x and y
products of the first plane's distance. Without `right` 16 bytes with a reference to lead->ownBounds; 10 with unlike dot functions for the planes. About 22,800
forms (locals, and ten spellings of the three plane distances), none exact.

0x471ab0: without `origin` the 4 bytes at 0x245 stay in 10,000 forms (locals for the circle, the centre and the light, plane by reference, pointer or index, and
21 ways to write the distance to a plane).

## 0x470940 `ParallelShadow::Prepare`: compared with the 1.00 build

2027-01-02: 1.00 expands DotZYX as ours does (149 lines off, plain inline 174). Two of three places of the name `centre` are in 1.00 only with the name. For the name `right` both forms are found.

## 2027-01-02 (Prepare 0x470940, nothing replaced, evidence for three tags)

1.00 (0x46ab90) sets one more global at the start, from `mesh->transformOwner`. With that line our text gives the same code as 1.00. So the named values, the
name for the third row only and the second name for g_shadowCentre fit two builds. Without the name of the row: 25 bytes in 1.01, 10 lines in 1.00. Without `centre`:
9 bytes, 6 lines. `Vec3 d = g_shadowCentre; d -= o->ownBounds.center;`: 493 bytes, 33 lines.

## ParallelShadow::Prepare 0x470940, 2027-01-02: the caster material; the tags stay

The colors of the caster material are set with ColorF::Set, and the four products of `emissive` stand together (they were spread between the other stores). Same bytes.

`centre` and `right` stay: 1,482 combinations of row names, a name for the light row, the bounds by reference and the order of the loop's locals. Without `centre`
2 bytes differ at best (a reference to `o->ownBounds.center` or to the bounds instead). A shared inline function for the difference of the two centers, seven shapes:
17 bytes at best in Prepare, 729 in ProjectMeshes (0x471ab0), where the plain form has 16.

## 2027-01-02 (the second names for g_shadowCentre)

One inline accessor for both functions in place of `centre` and `origin`: 7 bytes in 0x470940, 59 in 0x471ab0, forced or not, by reference or by pointer. An inline subtraction: 17 and 733 at best.

## ProjectMeshes 0x471ab0, 2027-01-02: plain `inline` EmitVertex, nothing replaced

Cause of __forceinline: two calls of PlaneDistance (62 nodes each) use up the inline budget, so the third EmitVertex (340 nodes, 316 left) becomes a call. With the
three distances written out, plain `inline EmitVertex` is expanded three times and 4 bytes differ: the operands of the z product in one distance. That form also has `light` named
after the test of dn, `const SceneSphere& circle = face.circle;`, d written out, o.SquaredLength() and `int outside`. `origin` is still needed there.
About 6,100 forms around it (spelling of the products, EmitVertex, names for plane and positions): none exact.

## ParallelShadow::ProjectMeshes 0x471ab0, 2027-01-02 (tags kept)

270 more forms: `o` and `dd` as whole vectors (Vec3, Point3, copies, differences), EmitVertex plain or forced, whole-vector position. Without `origin` 16 bytes at best, EmitVertex only exact when forced.
DotZYX as plain inline: no node count within 900 of Prepare's gives the original's calls, also not with up to 29 more small sites at the end.
