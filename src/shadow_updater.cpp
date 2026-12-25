// ChunkList (0x4b9b20/0x4b9b50). 2026-12-14 (iteration 173): split from unk_4b8b10.cpp: after pair 0x4b9af0, same segment 0x4b9b11..0x4ba430 (pair 0x4ba410) as unk_4b9d30.cpp (not merged: no shared state shown).
// Formerly src/unk_4b9d30.cpp.
#include <string>
#include <string.h>
#include <math.h>
#include <stdexcept>
#include "mesh_model.h"
#include "shadow_updater.h"
#include "x87_cross.h"
#include "x87_xform.h"
#include "vec3.h"
#include "vec2.h"

// 2026-12-24 (iteration 336): ChunkVec / ChunkInsert were the std::vector::push_back. Previous lines: commit f36ec135.

// FUNCTION: RALLYTROPHY 0x4b9b20
// original: FUN_004b9b20
ChunkList::~ChunkList() {}

// FUNCTION: RALLYTROPHY 0x4b9b50
// push_back is really an inlined vector::insert(end(), 1, x) with x a reference to the chunk element (see StageInsert in unk_40c280.cpp)
// original: FUN_004b9b50
void ChunkList::AddFlagged(MeshModel* model)
{
    for (unsigned i = 0; i < model->chunks.size(); i++) {
        MeshChunk* c = model->chunks[i];
        if (c->material->flags & 0x100) items.push_back(model->chunks[i]);
    }
}



// 2026-12-24 (units): from here on the former src/unk_4b9d30.cpp, the same object of the original (no ctype guard between them).
// RenderBody::Update (0x4b9d30): fpatan-based shadow UV projection over a mesh list.


// 2026-12-15 (iteration 230): V3D (tmp) and V3Sub retired: `Vec3 r = *(Vec3*)&w - *(Vec3*)cam->pos;` is Vec3::operator- 0x414330 (ShadowUpdater::Update stays NONMATCHING, 1723 bytes as before, differing 1096 -> 945):
#if 0
struct V3D { float x, y, z; V3D() {} };
#endif
// 2026-12-15 (iteration 231): V3E is Vec3 (w / av below). Old line:
#if 0
struct V3E { float x, y, z; V3E() {} ~V3E() {} };
#endif
#if 0
struct V3Sub { float x, y, z; float* Sub(float* out, const float* o) const; }; // 0x414330
#endif

// Translation . row, written z, y, x as the original does (fixes the operand order of the inverse-matrix sums).
// 2026-12-22 (iteration 311): DotZYX over the matrix rows, as the exact ParallelShadow::RasteriseObject 0x4721b0 (src/unk_46fdf0.cpp).
// Previous lines (Dot3 over float pointers): commit 80d23ce6.
static inline float DotZYX(const Vec3& a, const Vec3& b) { return a.z * b.z + a.y * b.y + a.x * b.x; }
#if 0 // 2026-12-17 (iteration 261): ScenePoint (the SceneNode position and ScenePoint::operator-'s result). Old line:
static __forceinline void Set3(float* d, const Vec3& v) { d[0] = v.x; d[1] = v.y; d[2] = v.z; }
#endif
#if 0 // 2026-12-22 (iteration 312): the eye row is assigned as axes.Row(3) = cam->position; no user left. Old line:
static __forceinline void Set3(float* d, const ScenePoint& v) { d[0] = v.x; d[1] = v.y; d[2] = v.z; }
#endif
// NONMATCHING: RALLYTROPHY 0x4b9d30 (draft: the world-point transform (centre*matA + pos) is the Xform asm block (frame now ebp as original; 1563 vs 1750 bytes, ~1395 differ mostly from shifts). Remaining: EH state 3 and sub esp 0x224 (ours 2 / 0x210), the original reuses the arg slots [ebp+8..0x14] for temporaries (more asm), different dot-product order in the vertex loop)
// Tried 2026-10-30 night: cam/body matrices via local pointers (cm), 4 early + 5 late dtor objects (V3E w/tmp/X5) gives sp 0x224, EH state 3 and 1748 bytes (326->316 insns; cm alone 308); operand order of the translation products ignores source order, matrix slots ignore declaration order (original: invBody -0x230, invProd -0x1f0, clip -0x1b0, invCam -0x170, invAxes -0x130, prod -0xf0); X5 candidates u/a/d/up all worse.
// Tried 2026-11-01 re-pass: vertex loop and pre-loop scaling rewritten to the original's fadd association (clip scaled in place after the q copy; u=(g3+g1)+(f4+ang), v=(f8-g2)-g4; a rounding fix, 316->319 insns only because of slot cascade); matrix declaration order (6 orders, incl. original slot order) and q.m[16] position make no difference to slots; temps/volatile on g2/g4 and bm-sum temp variants worse; 313-331 insns differ, too far for permute.
// Pass 2026-11-13: cam via cam->matB for x/z, (float)sqrt in all DAT/sqrt (fdivr mem form), up[] declared then assigned (269 -> 260 insns differ, 1278 -> 1228 bytes, size 1713 -> 1710); declaration order of tmp/d/up/u and operand order of the invBody/invCam translation sums change nothing; len stays on the x87 stack (original spills it to a temp), pointer-local hoist before len interleaves like the original but loses insns.
// 2026-11-18: a/u normalises in ContactList form (double held y/z, sqrt assigned back into the first-loaded double, float copy ukf for u[0]) reproduce the original's fsqrt/fstp st(2)/fstp st(0) cores: raw 596 -> 580, 1710 -> 1722 bytes. Failed: same form or inline Len/operator*= members or by-value Len3 on d (598-607), swapped len term order and double zl for len (no gain).
// 2026-12-05 (math.h f-wrapper sweep): 1225 -> 1224 bytes (1722 vs 1750), 594 -> 484 insdiff lines: `sqrtf` in the d[] normalise (s = DAT_004e1348 / sqrtf(..)); the a/u normalise site stays (float)sqrt (1226 bytes as sqrtf).
// 2026-12-05 (asm->inline-helper sweep): the centre transform block as X87XformT(&w.x, centre, body->matA, body->pos): 1224 -> 1297 bytes (1716 size), insdiff 486 -> 594; with the old mA/mT/mO/mP locals passed in it is byte-identical. Not kept.
// 2026-12-06 (rung 10, Sonnet): an inline Dot3(t, r) = t[2]*r[2] + t[1]*r[1] + t[0]*r[0] for the invBody/invCam/invProd translation sums reproduces the original's operand order (trans first, row first only for the x term): 1228 -> 1125 differing bytes. Loop header now `i < meshes.size()` without the empty() test, `int n = m->count; n > 0` (signed jle) and one `ShadowMesh* m = meshes[i]` local (original keeps the mesh in one register): size 1722 -> 1714. Still open: invCam x term is trans-first in the original (invBody's is row-first), the loop's g2/g4 spill temps (1.00 shows the same g1-on-stack/g2,g4-spilled pattern, so it is source shape, not the 1.01 edit; plain, named, array, struct, aliased-pointer and Dot3 variants of g1..g4 never spill), z*z+x*x order of the cam test, frame 0x214 vs 0x224.
// 2026-12-08 (rung 2, ScenePoint lever): 0x414330 is ScenePoint::operator- and 0x472c90 is Mat4Local::SetInverseOf (ViewMat name only), so calls.py differences are naming. Retyping the d[] difference as ScenePoint (direct, const ScenePoint& temp, named, assign, ptr, outer scope, dx/dy/dz locals) gave 1691-1721 bytes, 495-517 insdiff lines vs 504 baseline, no exact gain; x*x+z*z vs z*z+x*x in the cam test is normalised away. Not kept. Open: the original computes cam->pos / matA pointer temps early (interleaved with the len sqrt, len spilled to a temp), ours after ang.
// 2026-12-09 (iteration 121, rung 3b): ang from named double zl = z/len, xl = x/len (x87-stack doubles): insdiff 174 -> 160, size 1714 -> 1715, differing 1125 -> 1143 (kept: natural, closer in size/structure). No gain: float zl/xl, sqrtf len, double len, double x/z (x double gives fcompp, original fcomp mem), decl order invAxes/clip/q (slots ignore it; original slot order has invAxes below invCam, ours swapped; ref-count nudges on invCam/invAxes did nothing), g1..g4 as volatile locals / outer-scope g2,g4 / separate uu,vv / accumulated sums / statement reorders (VC6 forwards every single-use g into the u/v trees; the original spills g2,g4 to temps, which with len and the z copy explains the 16 extra frame bytes 0x224 vs 0x214, still unexplained).
// Merge review 2026-12-09: `double zl = z / len; double xl = x / len;` are one-use temps (steering, not exact) and
// differing bytes rose 1125 -> 1143; NOT merged, source unchanged.
// 2026-12-13 (iteration 134, rung 3b, ~45 compiles): natural: f4 before f8 (original order), `unsigned i = 0` hoisted above the clip scaling (original loads meshes.begin there), mA/mT/mO/mP pointer locals hoisted out of the asm block to just before len (interleave with sqrt like the original): 1125 -> 1107 differing bytes, 1714 -> 1723 size, insdiff 314 -> 304. Variant with the pointer locals before `float z` gives 979 bytes but 317 insdiff lines (scratch/vG.cpp). No gain: sqrtf len, named zl/xl, atan2(z/(double)len, ...) (300 lines but 1194 bytes), z*z+x*x term orders (normalised), accumulated-sum test/len, double z, cm-based cam reads, p[12..14] store order. Left: len spilled to a float temp (original fdiv mem), z int-copy scheduled before fld x, EH/frame 0x224, Xform asm block.
// 2026-12-14 (iteration 145, rung 3b, ~22 compiles): natural: atan2(z / len, x / len) without the redundant (double) casts (insdiff 304 -> 300, size 1723 same, differing 1107 -> 1109). No gain: double len, sqrtf len, z / (double)len (1725 bytes, 308 lines), z*z+x*x term orders, z/x declaration order, extra initialised int locals (reactor, 309), double ang, n != 0 loop test (307), meshes.size() without cast, one-use aliases of z. Left as in iteration 134.
// 2026-12-14 (iteration 151, rung 3b, ~64 compiles): natural: loop walks a `meshes.begin()` iterator declared next to `unsigned i = 0` (original loads the vector begin before the clip scaling), and the atan2 angle is written back into z (original keeps ang in z's dead arg slot [ebp+0xc], as it does f4): insdiff 300 -> 279, differing 1109 -> 1085, size 1723 -> 1714. Variants kept in scratch: x read before z (988 bytes but 304 lines), atan2((double)z / len, ...) (272 lines, 1209 bytes), d[] normalise as double dy + CSE'd r[2] (core fsqrt/fstp st(2) matches, 270 lines but 1234 bytes: d[2] reloads from r so eax stays busy and the X87Cross pointer setup moves late; needs D2 held on the x87 stack plus a copy for the square). No gain: d[] as V3D struct, len in a struct member / via pointer / CSE'd sqrt twice, sqrtf len, z*z+x*x and x/z reads via cm, invProd/invCam Dot3 term order and base spellings (VC6 canonicalises), moving the z read before the p zero stores (the z int copy still hoists above the invProd sums), one iterator vs index, f4 reuse alone (299).
// Merge review 2026-12-14 (iteration 151): kept the mesh iterator only. Writing the angle back into `z` (dropping `ang`) reuses a variable just to share the original's slot (steering while not exact).
// 2026-12-14 (iteration 161, rung 3b, ~32 compiles): natural: the loop's u/v written as `v->u = g1 + g3 + f4; v->v = f8 - g2 - g4;` without the uu/vv temps: differing 1098 -> 1096, insdiff lines 162 -> 158 (size 1723 same). No gain: g1..g4 as accumulators/expressions in any mix, all four as inline Row3 helpers (1729), PutUV/PutU/PutV inline helpers, u stored through a separate float* (1102), raw float* vertex walk, f8 before f4 (1099, f4/f8 arg slots still swapped vs original +0xc/+8), second uses of g's (they stay on the x87 stack instead of spilling). The original computes g1, g2(spill), g3, g4(spill) BEFORE the v->u store; ours forwards g2/g4 past that store, so no VC6-natural source found that blocks the forward. Left as in iteration 151.
// 2026-12-17 (iteration 256, math-level sweep): sqrtf at the first site 947 (worse); (float)sqrt at the d[] normalise kept (945 -> 942).
// 2026-12-17 (iteration 259, structure, ~75 compiles): 942 -> 1195 differing (positional: frame now 0x224 = original, 1723 -> 1704 B), raw insdiff -/+ lines 463 -> 366, --norm 171 -> 94. BEHAVIOUR FIX: `av`, `up`/`u`, `d` and the c0..c2 camera copy are the rows of ONE Mat4Local `axes` (side, up, view direction, eye; the original's -0x4c..-0x10 block, EH state 5 = axes, not a Vec3): SetInverseOf(axes.m) reads the 3x3 rows at stride 4, so passing &av.x read unrelated stack floats as rows 1-2; and invAxes.m[13]/m[14] paired up/d's z with the camera's y (`u[2] * c1 + u[1] * c2`), now proper dots in the original's (y, z, x) order (m[12] keeps (x, z, y)). The second cross writes into the up row itself (re-orthogonalised up; the original's -0x3c). Also: Mat4Local declaration order axes, invAxes, clip, q (ehmap: state 6 = the SetInverseOf target, 7 = clip, 8 = q; bytes unchanged); the difference copied out of the operator- temporary through Set3 (no named Vec3: the original has no EH state for it; was state 9); the centre transform through the X87XformT inline (the original's param homes -0x58/-0x50 are shared with X87Cross's, i.e. an inline function, not hand-scheduled locals; the mA/mT/mO/mP one-use pointers are gone); x and z normalised in place (`x /= len; z /= len;`, the original spills len and divides from memory: fstp len; fdiv len; fld z; fdiv len); eye filled with Set3(eye, cam->pos) (reads [edi], [edi+8], [edi+4] off one &cam->pos base as the original). Old body: commit a150de8.
// No gain (iteration 259): d normalise as double z/y holds in z, y, x order (norm 102-136), plain z*z + y*y + x*x (104), d/up as float[4] probe, c at function top, renames of invBody/invProd/invAxes for the slot ties (only toBody/toProd and swapped names flip invBody/invProd; none flips invCam/invAxes), Vec3 assignment through a cast for the temporary (same), header probe without ~Vec3 (same frame: the temporary stays at the frame bottom). Left: the operator- temporary sits at the frame bottom (orig -0x60 next to this, with the -0x58/-0x50 inline-param pool and len), so every slot below w is shifted by 0x10-0x1c; ang in a frame slot (orig cam's arg slot +0xc, as is f4; f8 at +8); z int copy hoisted into the invProd block; the X87Cross param homes are stored before the operator- call (orig after); dir normalise holds dir.z twice (fstp st(2) core); loop g2/g4 spills; Dot3 x-term operand ties.
// 2026-12-17 (iteration 260): Mat4Local is SceneTransform and ShadowBody::matA / matB are SceneTransforms (include/unk_4b9d30.h): the matrix locals are SceneTransform, SetInverseOf takes the source matrix (body->matB, cam->matB, prod, axes) and Multiply its two operands by pointer (&body->matB, &invCam / &invAxes); bm / cm / matA reads go through .m. Same bytes (1704 B, 1195 differing, raw 366). Previous text: commit fe7f1da.
// 2026-12-17 (iteration 261): ShadowBody is SceneNode (include/unk_4b9d30.h): body / cam are SceneNodes, matB = world, matA = local, pos = position (ScenePoint, so w is a ScenePoint and Set3 takes one; w - cam->position is ScenePoint::operator-, the same 0x414330). Same bytes (1704 B, 1195 differing, raw insdiff 366 identical); the other three TUs including unk_4b9d30.h identical per function.
// 2026-12-18 (iteration 261 merge): ShadowBody retired for SceneNode (matB -> world, matA -> local, pos -> position, Vec3 w -> ScenePoint); the pre-retype lines are in git commit 52d9fe9.
// 2026-12-20 (iteration 279, 1 compile): behaviour fix: x87check --sym --resolve showed the dir normalisation's squared length added
// (z + x) + y by VC6 where the original adds (y + z) + x; `x*x + (y*y + z*z)` keeps it. 1195 -> 1212 differing (1704 bytes), differing
// x87 events 16 -> 3 (the rest are store-schedule pairs).
// 2026-12-20 (iteration 280, 1 compile): behaviour fix: x87check --sym --resolve --locals (stack locals named per function) showed
// the vertex loop's g1 / g2 re-associated: the original adds (cl[8]*z + cl[4]*y) + cl[0]*x as written, VC6 had turned ours into
// (cl[0]*x + cl[8]*z) + cl[4]*y (the cl[] terms are clip-matrix locals, so the per-event local names hid it). Explicit parentheses
// keep the written grouping: 1212 -> 1204 differing (1704 bytes), differing x87 events 3 -> 1, regrouped sums 2 -> 0.
// 2026-12-20 (iteration 282, 4 compiles): raw insdiff -/+ lines 366 -> 354 (1704 bytes, 1204 differing unchanged, --norm 84). Kept:
// the dir row assigned as `axes.Row(2) = w - cam->position` (SceneTransform::Row, iteration 281; the Set3 copy before) and its length
// as `axes.Row(2).Length()` (Vec3::Length, the shared-length lever's inline member; the same expression tree, x87check 0 regrouped, the
// 1 differing event is the clip-row event as before); Length alone 364. Not kept: the normalise multiplies through Row(2) members (364).
// Left: the original's [z, y] x87 holds in that length (`fld z; fld y; fld st(1)`, fstp st(2) core) and z * inv from the held z.
// 2026-12-21 (iteration 284, ~20 compiles, nothing kept, 1204 / raw 354 / --norm 84 unchanged): the iteration-283 lever (Vec3::Length on a
// local copy gives the [z, y] holds) does not reach the dir row: `Vec3(axes.Row(2)).Length()` (1202, raw 364), a named `Vec3 dd = axes.Row(2)`
// copy (copy-propagated back onto the row, raw 351 / --norm 123, + an EH state), `Vec3& dv = axes.Row(2)` for the assignment, length and
// scale (raw 364), the length on `axes.m[8..10]` (raw 366): z alone is held. FINDING (diagnostic, not kept): the holds come when the rows are
// Vec3 MEMBERS of the local, not elements of SceneTransform's float m[16]: a scratch struct { Vec3 side; float; Vec3 up; float; Vec3 dir;
// float; Vec3 eye; float; } for axes gives the original's `fld z; fld y; ... fsqrt; fstp st(2); fstp st(0)` dir core with the same EH
// structure (1729 B, 1159 differing, raw 356, --norm 88); with POD rows (no ctor) it does not (raw 380). Lead for the include/ owner: a
// matrix whose rows are Vec3 members (the original's -0x4c..-0x10 block). Also found: the original computes the X87Cross argument homes
// (lea dir / up / side) AFTER the operator- call, as address expressions at each call, not from the side / up / dir pointer locals
// (those rows passed as `&axes.m[0]` .. at the calls: the leas move after the call as in the original, 1722 B, but 1217 differing, raw 362,
// --norm 98: not kept). No effect: the p[] zero stores after the z read (the iteration-283 zero-store lever), renames ang -> angle /
// phase / u0, f4 -> u0, len -> d, z / x -> cz / cx (identical bytes: the ang / f4 slot is not a name-keyed tie).
// 2026-12-21 (iteration 285, 3 compiles, nothing kept, 1204 unchanged): SceneTransform with Vec3 row members (include/scene_object.h probe,
// restored: `float m[16]` -> a member struct {Vec3 right; float; Vec3 up; float; Vec3 forward; float; Vec3 pos; float;} with operator[] /
// float* conversion, so the m[k] users compile unchanged): 1824 B / 1496 differing, and no `fstp st(2)` hold; the same wrapper over a
// plain float v[16] is 1704 / 1220 (the wrapper itself is near-neutral, the Vec3 rows cost). The rows also turn every matrix copy
// member-wise (Vec3's user operator=): SceneNode::CopyFrom 0x4b2a10 257 -> 407 B (the original copies local / world with rep movsd).
// 2026-12-22 (iteration 293, ~40 compiles): 1204 -> 1182 differing (1704 B), raw insdiff 354 -> 352, --norm 84 -> 76, x87check 0 regrouped.
// Missing-code check first: insdiff --resolve --hidden shows only alignment pairs of the q scale constants, calls.py the same 7 calls,
// so the 46 short bytes are structure, not a lost call / store: dir length holds (-25), loop g2 / g4 spills (-20), the second
// X87Cross's argument leas (-9). Kept: the angle and the clip translation are ONE u offset (`float uOffset = angle-term; ..
// uOffset += cl[12];`): the original keeps both in cam's dead arg slot [ebp+0xc] (one web), so the u offset now sits there and f8 in
// body's slot [ebp+8] as in the original (before: ang -0xa4, f4 [ebp+8], f8 [ebp+0xc]); `u0` instead of `uOffset` is identical. The
// X87XformT matrix-pointer home moved to a new slot (-0xa4; the original's -0x58 is in the pool next to the operator- temporary).
// (Iteration 151's "f4 reuse alone" was measured on another base; here it is the gain.) Findings, not kept: (1) the operator-
// temporary is at the frame bottom because it is a full-expression temporary; bound to a name in a block (`{ Vec3 toW = w -
// cam->position; axes.Row(2) = toW; }`, or `const Vec3&`) it gets NO EH state (no call while alive: ehcheck same structure) and a
// ranked slot at the original's -0x60 between `this` and axes; with the X87Cross arguments written as `&axes.m[0]` .. at the calls,
// invBody / invProd / invAxes / invCam / q / prod / clip / w / this / the temporary all sit at the original's offsets (only axes -0x54
// vs -0x4c: the inline-param home is still a top slot): 1038 differing, raw 273 but --norm 113, because VC6 then copy-propagates the
// row from the named object (the original copies x / y out of [eax] and reloads them); a one-use name, so not kept. Without the
// block name `{ axes.Row(2) = w - cam->position; }` and an inline SetDiff(d, a, b) { d = a - b; } keep the bottom slot. (2) The Cross
// arguments as address expressions alone: 1725 B, 1109 differing but raw 414 / --norm 82 (iteration 284 saw the same). (3) Renames
// for the matrix slot ties (worldToBody / worldToCam / camToBody / worldToLight, *Inv, view / lightView, toCam / toLight, camView):
// only toBody / toProd flip invBody / invProd (1180), invCam / invAxes never flip (equal counts 5 / 5 and not a name tie).
// 2026-12-22 (iteration 310): 1704 -> 1743 bytes (original 1750), 1182 -> 1047 differing, raw insdiff -/+ 352 -> 108 lines, --norm 76 -> 68, x87check
// --sym --resolve --locals 26/26 events, 0 differ. Kept: (1) Vec2 results in the vertex loop (the loop is now
// the original's instruction for instruction, temporaries at [ebp-0x58] / [ebp-0x50]; only the clip / q offsets differ); (2) X87Cross arguments as &axes.m[k] with the rows
// read as axes.m[] (no row pointer locals). Not kept: x * x + (z * z) in the cam test (116, a no-op parenthesis); z, y double
// copies of the view direction (1744 B, 979 differing, raw 137: one-use temps); Normalize(Vec3&) / Length3(x, y, z) helpers
// for the three normalisations (worse, the side / up holds are lost); rows as a local struct of Vec3 members (cast to
// SceneTransform, diagnostic: no dir hold through a helper). Left: the view direction's [z, y] x87 holds, the first X87Cross's
// argument homes are stored before the operator- call (original after), the second X87Cross reuses the first one's homes
// (original stores new ones after each length), temporary slots.
// 2026-12-22 (iteration 311): 1743 -> 1750 bytes (the original's size), 1047 -> 60 differing, raw insdiff -/+ 124 -> 44 lines, x87check --sym --resolve
// --locals 26/26, 0 differ, 0 regrouped, 0 swapped. Previous lines: commit 80d23ce6. What did it: (1) the view direction is normalised like the
// other two rows (y / z held as doubles, TriCollector's spelling in src/unk_418760.cpp): the [z, y] holds; all three sums are one
// parenthesised expression, which leaves no x87 copy entries (op 162) in the scheduling window; (2) w declared before x / z: its EH marker is
// a scheduling barrier and keeps the z copy behind the invProd sums; x declared before z; (3) DotZYX(Row(3), Row(i)) for the inverses' translations and the
// original's grouping written out for invProd and invAxes. The argument homes of both X87Cross calls are right now: they were a window
// position, not an address expression. Left: operand order of four products (symbol numbers), and the 81-entry window
// before Multiply(clip) (the original's second window has at most one entry without code between side's y * y and the invAxes.m[13] store).
// 2026-12-22 (iteration 312): 1750 bytes, raw insdiff -/+ 44 -> 22 lines. Previous lines: commit 8b843699. The scheduling windows match now: the
// 81-entry windows counted from the function start need no x87 copy entry (op 162) in the side / up lengths (unparenthesised sums, which VC6
// orders as the original does) and none for the float copies of the scale (`(float)dk * axes.m[8]`, no dkf / ukf locals). The direction's
// sum keeps its parentheses: unparenthesised VC6 adds x * x first (the original (z + y) + x). The up row, the eye row and the cleared
// translation row are whole-vector assignments through Row(i), which sets the count of the function's own symbols: the inlined DotZYX
// parameters are numbered after them, and an x term's operand order is that number mod 8 (all six body / cam sums match; tried
// with 0 to 39 dummy locals: they match only for multiples of 8). Left: pair order in invProd.m[13] and invAxes.m[13] / m[14], pair and
// operand order in invProd.m[12]: p1 < p13, p2 < p14 but p12 < p0 (first-use numbers), and row 3 of axes with [13] numbered well above [14].
// 2026-12-23 (iteration 315): body unchanged (16 bytes); both conditions confirmed with assigned dummy variables (diagnosis only). Two more symbols before prod's sums (first field number 24) with
// m[12] = (z + x) + y and m[13] = (y + x) + z, translation first in the x term, make the three invProd sums equal; 22 more symbols in all before `axes.Row(3) = cam->position` (axes.m[14] the last number
// of a block of 32, axes.m[13] the first of the next) make the three invAxes sums equal with the text as it is. Ten fewer would do as well (computed). Tried: one shared Normalize(Vec3&), Dot forms by
// reference with 0 to 39 dummies, no bw / cw references, y / z / k shared by the three normalisations: none.
// 2026-12-23 (iteration 316): body unchanged (16 bytes, raw insdiff 22). The vertex loop's condition is computed: with the two numbering conditions of
// iteration 315 met by dummy variables, the loop still differs only in b's q.m[0] / q.m[8] (and [1] / [9]) products. Their order follows the q field number
// plus the number (mod 4) of the address temporary of normal[k]: normal[0]'s must be above normal[2]'s. Accumulated sums for b (`bx = q.m[0] * n0;
// bx = q.m[8] * n2 + bx; bx = q.m[4] * n1 + bx;`, as in ParallelShadow::RasteriseObject 0x4721b0) meet it: with 2 + 20 dummies the function is
// exact (diagnosis only). No dummy-free form found. Lead, not merged: a __forceinline SetInverse(out, m) (SetInverseOf + three DotZYX) for invBody / invCam
// only, component stores for the zero and up rows, accumulated b and reordered invProd sums: raw insdiff 8 (without the last two: 12).
// 2026-12-23 (iteration 319): body unchanged (16 bytes, raw insdiff 22). Tried: one Dot helper for the invProd / invAxes translations (either order: 46
// to 74 raw lines); a SetInverse(out, m) helper for invBody / invCam in 8 signatures (143 with inline, 212 to 224 with __forceinline; the raw 8 of
// iteration 316 was not reproduced); about 270 mixes each of component / whole-row stores, accumulated b and sum orders: best 18 raw lines, not exact.
// 2026-12-23 (iteration 323): body unchanged (16 bytes). tools/v100log.py lists no dropped log call for this function, so dead DEBUG_LOG calls give no
// symbols here. 11 forms (b accumulated in b.x / b.y by `=` or `+=`, references to prod / axes for the translation sums): 29 to 54 raw lines, 22 now.
// 2026-12-23 (iteration 330): body unchanged (16 bytes). Confirmed again: 2 + 20 assigned dummies, the reordered invProd sums and accumulated b are exact.
// Computed with key.py (checked against six builds): unparenthesised sums are sorted by the sum of the two field numbers, so ONE text for the three
// invProd sums (6 term orders, 2 factor orders, with or without parentheses, any start number, one block jump) gives at most one of the three rows. DotZYX
// for all four inversions with 0 to 15 dummies: 48 raw lines at best. So prod's fields are numbered by something before these sums, or the three texts differ.
// 2026-12-23 (iteration 331, 384-form grid): body unchanged (16 bytes, raw insdiff 22). Dummies again: 2 + 20 is exact, 1 + 20, 2 + 19 and 2 + 21 are not;
// 2 + 10 is not either (30 raw lines, with accumulated b), against the "ten fewer" computed in iteration 315. Grid: invProd as now / reordered /
// DotZYX, member stores for the zero, up and eye rows, accumulated b, no bw / cw references, y / z / scale shared by the three normalisations, no
// cl pointer. Best 18 raw lines: the reordered invProd sums alone, whose three rows are not spelled alike, so not kept. None exact.
// 2026-12-23 (iteration 332, about 545 forms, body unchanged, 16). Traced: the sort key of a product of two fields of local objects is
// (larger number + 2 * smaller number) mod 2048, larger key first; a square is 3 * number. (Corrects iteration 330, which used the plain sum.)
// Numbering: own symbols first, then the inlined code; a field at offset 0 of an object passed by reference is numbered at the inline
// dereference, the y and z fields in a later pass. So one uniform text can give rows with different operand orders, as the original has.
// LEAD, not merged: analysis/leads/shadowupdate_332_uniform.patch, the same helpers for all four inverses, three normalisations and both cross
// products: 1750 bytes but 83 differing, and dir's length is summed in another order (x87check differs). Seven to nine more own symbols
// before the inlined code make the three invProd sums right. Open there: dir's y and z numbered above m[8]; invAxes m[13] and m[14] need
// the order y, z, x while m[12] needs x, z, y. The 1.00 counterpart 0x4b5400 has no additional computation that could supply the symbols.
// 2026-12-23 (iteration 334, 47 single forms and a grid of 288, body unchanged, 16). One SetInverse() helper for all four inverses with the three
// normalisations as below: 47 differing, x87check 0 of 26, b right as it stands (no accumulated sums). With 8 assigned dummies (diagnosis) all three invProd
// sums are right too and 18 raw lines are left, all in invAxes. Computed for those: write D for y - z of the eye row's numbers and g for y - z of a
// row's; right needs D + 2g < 0, up and forward need D + 2g > 0. So up's and forward's z must be numbered before their y, right's must not. A row
// setter that writes z first breaks forward's length (90 raw lines). A named Vec3 or const reference for w - cam->position gets a slot of its own (frame + 8):
// ruled out. No text that spells the three invProd sums alike in the body itself fits (72 texts, 32 starts in 6 blocks, 64 next blocks, by the key rule).
// Lead, not merged: analysis/leads/shadowupdate_334_inverse_helper.patch.
// 2026-12-24 (iteration 335, body unchanged, 16). FOUND: the inverse's translation is one inline level deeper: SetInverse(out, m) = SetInverseOf + SetTranslation(out, m)
// with one Dot(m.position, row) in x, y, z order on MatrixRow. With it all nine sums of invBody, invCam and invProd are right WITHOUT dummies (one level: invProd's
// first sum was right in none of 300 dummy counts); `q = clip` and clip.m[] without the cl pointer belong to that form. Lead A,
// analysis/leads/shadowupdate_335_A_one_inverse_nested.patch: only the three invAxes sums are left, x87check 0 of 26; not kept: Row(i) and member assignments are mixed by score.
// Left, traced, in invAxes only: right needs its x term first and z before y; up and forward need y, z, x. A chained `axes.m[4] = axes.m[6] = 0.0f` names up's z
// first and makes up's sum right, but moves the sums before it. Length() as a member of MatrixRow (no y / z locals, x * x + y * y + z * z) gives side's and up's lengths
// with one text (lead C); in dir its x is numbered too high. A free Length with z, y doubles makes up's and forward's sums right, not three length orders (lead B).
// 2026-12-24 (iteration 336, body unchanged, 16; 143 compiles). LEAD D, not merged (71 bytes, x87check: 1 regrouped, the forward length): lead A with one inline member
// MatrixRow::Normalize() { len = (float)sqrt(x * x + y * y + z * z); k = 1.0f / len; *this *= k; } for all three rows, no y / z / k locals here. Traced: k is numbered before
// the x of `right` (first used inside the helper) but after the x of `forward` and `up` (assigned before it): this gives the original's x / k factor orders from one text.
// Rows as Vec3& (Row(i), accessors) or through a float* do not hold y and z on the x87 stack as the original does: ruled out. Left, computed: (1) forward's y and z
// temporaries need numbers <= 1023 and right's >= 1024, now 1054 / 1056 and 1083 / 1085: 33 to 59 numbers fewer before them; (2) up.x and forward.x need numbers of the body's
// own symbols (below 203, now 585 / 581), their y and z the late ones; (3) own symbols + 6 (mod 8), the two of (2) included. With (2) and (3) met by a diagnostic all twelve
// inverse sums are right and only forward's length order is left. No source for (1) to (3) found. The DAT_ constants as literals (1.0 / 3.1415927f for the last): same bytes.
// 2026-12-24 (iteration 338, body unchanged, 16; about 230 compiles). LEAD E, not merged: lead D with two more row members, prod.position.Clear() and axes.up.Set(0, 1, 0), instead of
// `= Vec3(x, y, z)`. Traced (with Set for both): condition (1) of iteration 336 is met, forward's y / z temporaries are 1014 / 1016 and right's 1035 / 1037, so forward's length is summed as in
// the original; the six body / cam sums are right without dummies. Left: the term order of invProd.m[14], invAxes.m[13] and invAxes.m[14] (y, z, x wanted, the x term comes first).
// Condition (2) stands: up.x and forward.x below about 205, position.x and right.x late. No source found.
// 2026-12-24 (iteration 338, follow-up on lead E, code unchanged). The symbol numbers are replayed exactly from a trace (temporaries and own / field symbols take
// blocks of 32 from one counter, freed numbers are reused last in first out). No single insertion or removal at any place makes invProd.m[14] right together with the
// other two invProd sums. Computed: invProd needs 2 * number(position.x) + number(up.x) < 2048 <= 2 * number(position.x) + number(forward.x): position.x at 648 to 650 where up.x is
// 747 and forward.x 752 (it is 391). invAxes needs forward's and up's y / z below about 648, z before y, while right's stay above. The scaling loads y and z before k, so they are
// numbered after k: rows named in the body itself are ruled out. CORRECTION to iteration 336: up.x and forward.x with own numbers do not make the invAxes sums right on lead E.
// 2026-12-24 (iteration 342): 16 bytes, code unchanged; the vertex has Vec3 members (same bytes). Traced on lead E: numbers are given in three passes: (1) inlining: x of every row used directly;
// (2) forward substitution: y / z of prod.right and of the axes rows (a 12-byte row reference in statement order, a 4-byte `this` at the inverse sums, z before y); (3) the shared-expression pass: the
// rest. CORRECTION to iteration 338: the shared-expression temporaries lie in between, so a block opened in pass (3) starts at 1408 or 1440, not at 768. With 16 more own symbols (diagnosis only) the
// block ends between forward.y and forward.x of prod and all nine sums of invBody, invCam and invProd are right on lead E; only axes' up and forward are left. Their sums need y / z keys above x: own
// numbers, z before y, for both rows (`axes.up.x = axes.up.z = 0.0f; axes.up.y = 1.0f;` gives up's), while right keeps its numbers from the helpers. No natural text found that names forward's z first.
// invBody and invProd are never read, so the original had code here that VC6 removed as dead; such code would give the missing numbers (a guess).
// 2026-12-24 (iteration 344, code unchanged, 16): the amount of code in front alone is not the cause (NOTES 344): this body and lead E with 0 to 63 more own symbols times 0 to 992 more
// temporaries, and lead E with up to 703 own symbols, are never better than without. This speaks against the guess of iteration 342 that removed code in front explains the rest.
// 2026-12-24 (iteration 345, read again from the machine code; code unchanged, 16). LEAD F, not merged: analysis/leads/shadowupdate_345_F_scale_helper.patch, 12 bytes: one one-level SetInverse for all four
// inverses, MatrixRow::Normalize for the three rows, ScaleUV(row, k) for the seven scaled rows of clip and q (0.3f * 0.5f folds to the original's 0.15f) and plain x, y, z sums in the vertex loop. Ten of the
// twelve inverse sums are right without dummies or parentheses. Left: invAxes.m[13] and m[14], which VC6 adds as (x + y) + z, the original as (y + z) + x: the last bit can differ, so this body stays.
// Traced on lead F: the eye row's y / z are 1475 / 1476, up.x 546, forward.x 382; the y / z products have to sort before the x product, so up's and forward's y / z need numbers of about 1120 to 1300 (they are 755 to
// 758) or of the body's own symbols. Own names z before y (`axes.up.x = axes.up.z = 0.0f; axes.up.y = 1.0f;`, forward's length in the body as z, y, x) make all three invAxes sums right, but the scaling then
// loads k before y and z, and forward loses its x87 holds. Rows filled through a MatrixRow& of a free helper are numbered in statement order, forward and up before right.
void ShadowUpdater::Update(SceneNode* body, SceneNode* cam, const float* centre, float radius)
{
    SceneTransform invBody, invCam, prod, invProd;
    const SceneTransform& bw = body->world;
    invBody.SetInverseOf(bw);
    invBody.m[12] = -DotZYX(bw.Row(3), bw.Row(0));
    invBody.m[13] = -DotZYX(bw.Row(3), bw.Row(1));
    invBody.m[14] = -DotZYX(bw.Row(3), bw.Row(2));
    const SceneTransform& cw = cam->world;
    invCam.SetInverseOf(cw);
    invCam.m[12] = -DotZYX(cw.Row(3), cw.Row(0));
    invCam.m[13] = -DotZYX(cw.Row(3), cw.Row(1));
    invCam.m[14] = -DotZYX(cw.Row(3), cw.Row(2));
    prod.Multiply(&body->world, &invCam);
    invProd.SetInverseOf(prod);
    invProd.m[12] = -((prod.m[0] * prod.m[12] + prod.m[2] * prod.m[14]) + prod.m[1] * prod.m[13]);
    invProd.m[13] = -((prod.m[4] * prod.m[12] + prod.m[5] * prod.m[13]) + prod.m[6] * prod.m[14]);
    invProd.m[14] = -((prod.m[9] * prod.m[13] + prod.m[10] * prod.m[14]) + prod.m[8] * prod.m[12]);
    prod.Row(3) = Vec3(0.0f, 0.0f, 0.0f);

    Vec3 w;
    float x = cam->world.m[8];
    float z = cam->world.m[10];
    if (x * x + z * z < 0.001f) {
        x = cam->world.m[4];
        z = cam->world.m[6];
    }
    float len = (float)sqrt(x * x + z * z);
    x /= len;
    z /= len;
#if 0 // 2026-12-22 (iteration 293): the u offset is one variable, its angle part first and the clip translation added before
      // the loop (the original keeps both in one slot, cam's dead arg home [ebp+0xc]: one web). Old line (previous commit 9d51646):
    float ang = (float)((atan2(z, x) + DAT_004e2a20) * DAT_004e2a18);
#endif
    float uOffset = (float)((atan2(z, x) + 3.1415927f) * (1.0 / 3.1415927f));

    X87XformT(&w.x, centre, body->local.m, &body->position.x);
    SceneTransform axes, invAxes, clip, q;
    // axes: the light's frame, rows side, up, view direction and eye position (inverted like the matrices above)
    // 2026-12-22 (iteration 310): the rows are read as axes.m[] (no float* side / up / dir / eye locals; with the locals the
    // X87Cross arguments are not address expressions at the calls). Previous lines: commit 5acfd786.
#if 0 // 2026-12-20 (iteration 282): the view-direction row assigned from ScenePoint::operator- through SceneTransform::Row and its length
      // as Row(2).Length() (raw insdiff 366 -> 354; attempt line above the function). Old line:
    Set3(dir, w - cam->position);
#endif
    axes.Row(2) = w - cam->position;
#if 0 // 2026-12-17 (iteration 256, math-level sweep): back to (float)sqrt: 945 -> 942 differing. Old line:
    float s = DAT_004e1348 / sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
#endif
    // 2026-12-20 (iteration 279): parentheses keep the original's (y + z) + x (d8a61fb had none; VC6 computed (z + x) + y)
#if 0 // 2026-12-20 (iteration 282): Row(2).Length() (x87check --sym --resolve --locals: the same (y + z) + x tree, 0 regrouped). Old line:
    float s = DAT_004e1348 / (float)sqrt(dir[0] * dir[0] + (dir[1] * dir[1] + dir[2] * dir[2]));
#endif
    double dy = axes.m[9], dz = axes.m[10];
    double dk = 1.0f / (float)sqrt((dz * dz + dy * dy) + axes.m[8] * axes.m[8]);
    axes.m[8] = (float)dk * axes.m[8];
    axes.m[9] = axes.m[9] * dk;
    axes.m[10] = axes.m[10] * dk;
    axes.Row(1) = Vec3(0.0f, 1.0f, 0.0f);
    X87Cross(&axes.m[0], &axes.m[4], &axes.m[8]);
    double az = axes.m[2], ay = axes.m[1];
    double ak = 1.0f / (float)sqrt(axes.m[0] * axes.m[0] + ay * ay + az * az);
    axes.m[0] = axes.m[0] * ak;
    axes.m[1] = axes.m[1] * ak;
    axes.m[2] = axes.m[2] * ak;
    X87Cross(&axes.m[4], &axes.m[8], &axes.m[0]);
    axes.Row(3) = cam->position;
    double uy = axes.m[5], uz = axes.m[6];
    double uk = 1.0f / (float)sqrt(axes.m[4] * axes.m[4] + uy * uy + uz * uz);
    axes.m[4] = (float)uk * axes.m[4];
    axes.m[5] = axes.m[5] * uk;
    axes.m[6] = axes.m[6] * uk;
    invAxes.SetInverseOf(axes);
    invAxes.m[12] = -((axes.m[0] * axes.m[12] + axes.m[2] * axes.m[14]) + axes.m[1] * axes.m[13]);
    invAxes.m[13] = -((axes.m[5] * axes.m[13] + axes.m[6] * axes.m[14]) + axes.m[4] * axes.m[12]);
    invAxes.m[14] = -((axes.m[9] * axes.m[13] + axes.m[10] * axes.m[14]) + axes.m[8] * axes.m[12]);
    clip.Multiply(&body->world, &invAxes);

    float k = 0.3f / radius;
    for (int j = 0; j < 16; j++)
        q.m[j] = clip.m[j];
    float* cl = clip.m;
    unsigned i = 0;
    std::vector<ShadowMesh*>::iterator it = meshes.begin();
    cl[0] = cl[0] * k * 0.5f;
    cl[1] = cl[1] * k;
    cl[4] = cl[4] * k * 0.5f;
    cl[5] = cl[5] * k;
    cl[8] = cl[8] * k * 0.5f;
    cl[9] = cl[9] * k;
    cl[12] = cl[12] * k * 0.5f;
    cl[13] = cl[13] * k;
    q.m[0] = q.m[0] * 0.15f;
    q.m[1] = q.m[1] * 0.3f;
    q.m[4] = q.m[4] * 0.15f;
    q.m[5] = q.m[5] * 0.3f;
    q.m[8] = q.m[8] * 0.15f;
    q.m[9] = q.m[9] * 0.3f;
#if 0 // 2026-12-22 (iteration 293): uOffset (see above). Old line:
    float f4 = cl[12] + ang;
#endif
    uOffset += cl[12];
    float f8 = 0.5f - cl[13];
    for (; i < (unsigned)meshes.size(); i++, it++) {
        ShadowMesh* m = *it;
        ShadowVertex* v = m->verts;
        for (int n = m->count; n > 0; n--) {
            // 2026-12-20 (iteration 280): g1 / g2 parenthesised (behaviour fix, note above Update); previous text: 9fed5b1.
#if 0 // 2026-12-22 (iteration 310): g1..g4 are the Vec2s a / b. Previous lines: commit 5acfd786
            v->u = g1 + g3 + uOffset; v->v = f8 - g2 - g4;
#endif
#if 0 // 2026-12-22 (iteration 293): uOffset. Old line:
            v->u = g1 + g3 + f4; v->v = f8 - g2 - g4;
#endif
            // 2026-12-22 (iteration 310): the two 2D results are Vec2s built by the constructor: the loop is then the original's (one
            // vertex pointer, the x halves held on the x87 stack, the y halves in temporaries; g1..g4 as floats never spilled).
            Vec2 a((cl[8] * v->position.z + cl[4] * v->position.y) + cl[0] * v->position.x, (cl[9] * v->position.z + cl[5] * v->position.y) + cl[1] * v->position.x);
            Vec2 b(q.m[0] * v->normal.x + q.m[8] * v->normal.z + q.m[4] * v->normal.y,
                   q.m[1] * v->normal.x + q.m[9] * v->normal.z + q.m[5] * v->normal.y);
            v->u = a.x + b.x + uOffset; v->v = f8 - a.y - b.y;
            v++;
        }
    }
}
