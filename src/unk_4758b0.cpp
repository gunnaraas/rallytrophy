// Sky (0x4758b0-0x47648f): cloud/sky layers of a Stage (Stage+0x6ac, 0xf70 bytes).
// Map: analysis/range-4741a0.md.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_4758b0.h"
#include <math.h>

extern "C" void* fun_004aef30();

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

// A file-static 4x4 matrix (0x561b08) the constructor resets to identity.
static SkyMatrix s_skyMatrix;

// Static initialisers of the file-static matrix s_skyMatrix (0x561b08): wrapper, constructor thunk,
// atexit registration and destructor thunk.

// FUNCTION: RALLYTROPHY 0x4758b0
// SYMBOL: _$E21
typedef void Generated_4758b0();

// FUNCTION: RALLYTROPHY 0x4758c0
// SYMBOL: _$E18
typedef void Generated_4758c0();

// FUNCTION: RALLYTROPHY 0x4758d0
// SYMBOL: _$E20
typedef void Generated_4758d0();

// FUNCTION: RALLYTROPHY 0x4758e0
// SYMBOL: _$E19
typedef void Generated_4758e0();

// 2026-12-14 (iteration 187): chained stores written in ascending index order; the chain stores right to left, so the
// original's first store per group is the highest index (reloccheck consistency finding).
// FUNCTION: RALLYTROPHY 0x4758f0
Sky::Sky()
{
    layerCount = 0;
    direction.x = direction.y = direction.z = 0.0f;
    hasBase = 0;
    visibility = 0.0f;
    s_skyMatrix.m[1] = s_skyMatrix.m[2] = s_skyMatrix.m[3] = 0.0f;
    s_skyMatrix.m[4] = s_skyMatrix.m[6] = s_skyMatrix.m[7] = 0.0f;
    s_skyMatrix.m[8] = s_skyMatrix.m[9] = s_skyMatrix.m[11] = 0.0f;
    s_skyMatrix.m[12] = s_skyMatrix.m[13] = s_skyMatrix.m[14] = 0.0f;
    scale = 0.1f;
    s_skyMatrix.m[0] = s_skyMatrix.m[5] = s_skyMatrix.m[10] = s_skyMatrix.m[15] = 1.0f;
}

// FUNCTION: RALLYTROPHY 0x4759f0
// SYMBOL: ??0SkyLayer@@QAE@XZ
// Compiler-generated: the layer constructor the EH vector iterator calls (Sprite ctor, returns this).
typedef void Generated_4759f0();

// FUNCTION: RALLYTROPHY 0x475a00
// SYMBOL: ??1SkyLayer@@QAE@XZ
// Compiler-generated: the layer destructor (jumps to ~Sprite).
typedef void Generated_475a00();

// FUNCTION: RALLYTROPHY 0x475a10
Sky::~Sky()
{
}

// FUNCTION: RALLYTROPHY 0x475a70
void Sky::SetBase(const char* path, TextureLoader* loader, float scale_)
{
    scale = scale_;
    base.texture = loader->Load(path, 0x840);
    base.unk60[0] = 0.0f;
    base.unk60[1] = 0.0f;
    base.unk60[2] = 0.0f;
    base.unk60[3] = 0.0f;
    base.unk40[0] = 0.0f;
    base.unk40[1] = 0.0f;
    base.unk40[2] = 0.0f;
    base.unk40[3] = 0.0f;
    base.unk9c = 2;
    base.unk70[0] = 0.0f;
    base.unk70[1] = 0.0f;
    base.unk70[2] = 0.0f;
    base.unk70[3] = 0.0f;
    base.unk18 = 5;
    base.unk1c = 2;
    base.unk98 = 0xf;
    base.unk20 = 2;
    base.unk24 = 1;
    hasBase = 1;
}

// The render-state words of a sprite from +0x10 (unk10, unk14, unk18, ...).
static __forceinline int* SpriteStates(Sprite* s)
{
    return &s->unk10;
}

// original: FUN_00475b20
// FUNCTION: RALLYTROPHY 0x475b20
// The five parameters are an indexable SkyParams (operator float*): the pointer-derived store keeps source order
// and the layerCount reload after it.
// History: analysis/history/unk_4758b0.md
void Sky::AddLayer(const char* path, TextureLoader* loader, float p0, float p1, float p2, float p3, float p4)
{
    SkyLayer& layer = layers[layerCount];
    layer.unk18 = 5;
    layer.unk1c = 2;
    layer.unk14 = 1;
    layer.unk10 = 0;
    layer.unk9c = 2;
    layer.texture = loader->Load(path, 0x840);
    layer.unk60[0] = 0.0f;
    layer.unk60[1] = 0.0f;
    layer.unk60[2] = 0.0f;
    layer.unk60[3] = 0.0f;
    layer.unk40[0] = 0.0f;
    layer.unk40[1] = 0.0f;
    layer.unk40[2] = 0.0f;
    layer.unk40[3] = 0.0f;
    layer.unk70[0] = 0.0f;
    layer.unk70[1] = 0.0f;
    layer.unk70[2] = 0.0f;
    layer.unk70[3] = 0.0f;
    layer.unk98 = 0xf;
    layer.unk20 = 4;
    layer.unk24 = 1;
    SpriteStates(&layer)[2] = 2; // unk18; fakematch: pins it ahead of the parameter stores (see above)
    layer.params[SkyParams::Scale] = p0;
    layer.params[SkyParams::AlphaExponent] = p1;
    layer.params[SkyParams::OffsetGain] = p2;
    layer.params[SkyParams::Parallax] = p3;
    layer.params[SkyParams::RotationGain] = p4;
    layerCount++;
}

extern const float kHalfPi; // 0x4e1b28
extern const float kEight; // 0x4e2048 (8.0f)
extern int DAT_00501428;
extern int DAT_0050142c;

// FUNCTION: RALLYTROPHY 0x475c00
void Sky::Render(SkyDevice* device, Camera* camera)
{
    if (!hasBase) {
        return;
    }
    Vec4 clip;
    device->Slot44(1);
    Vec3 point = direction + camera->world.translation();
    device->Project(&clip, point);
    if (clip.z <= 0.0f) {
        return;
    }
    device->ToScreen(&clip);
    int iw = device->width;
    float w = (float)iw;
    int ih = device->height;
    float h = (float)ih;
    float k = kHalfPi / (camera->fov) * w;
    float y = ((SkyDevice*)DAT_0056b0ac)->GetAspect() * w;
    int vx, vy, vw, vh;
    ((SkyDevice*)DAT_0056b0ac)->GetViewport(&vx, &vy, &vw, &vh);
    float ar = w / h;
    y = (float)vw / vh / ar * y;
    float hx = k * scale * 0.5f;
    float hy = y * scale * 0.5f;
    float left = clip.x - hx;
    float right = clip.x + hx;
    float top = clip.y - hy;
    float bottom = clip.y + hy;
    float maxX = w + 10.0f;
    float maxY = h + 10.0f;
    if (right < -10.0f || left > maxX || bottom < -10.0f || top > maxY) {
        return;
    }
    device->SetTexture(&base);
    Color color(0xffffffff);
    Vec2 quad[4];
    quad[0].x = left;
    quad[0].y = top;
    quad[1].x = right;
    quad[1].y = top;
    quad[2].x = right;
    quad[2].y = bottom;
    quad[3].x = left;
    quad[3].y = bottom;
    device->DrawRect(quad, color, 1.0f, 1.0f);
}

// Scales v to unit length.
// 2026-12-17 (iteration 257): Sky::Update's normalisation of the projected sun position; through the reference the
// n.y product loads n.y first (`fld n.y; fmul inv`), as in the original (inline, the n.y operands were swapped).
static __forceinline void Normalize(Vec3& v)
{
    // 2026-12-22 (iteration 305): sqrtf (previous lines: commit 7e984d50).
    float len = sqrtf(v.z * v.z + v.x * v.x + v.y * v.y);
    float inv = 1.0f / len;
    v.x = inv * v.x;
    v.y = v.y * inv;
    v.z = inv * v.z;
}

// 2026-12-20 (iteration 280): the length of Sky::Update's `r - q`. The original sums (x*x + y*y) + z*z there (resolved
// x87 trees); Vec3::Length's unparenthesised sum is re-associated by VC6 in this function to x*x + (y*y + z*z), while
// its other users keep the written order (parentheses in Vec3::Length change the schedule of 14 exact users in 9 files).
static inline float GroupedLength(const Vec3& v)
{
    return (float)sqrt((v.x * v.x + v.y * v.y) + v.z * v.z);
}

// NONMATCHING: RALLYTROPHY 0x475eb0
// 1437 vs 1441 bytes, 57 insns differ (was 105); call sequence, FPU algorithm and all 18 EH states match.
// Levers 2026-11-17: k reuses prev's slot (one variable), pow exponent copied to a local `e`.
// Remaining: camera/this register swap (orig camera=esi, this=ebx; explains the late `mov bl,0xd` and lea esi,[ebx+..] in
// the loop; copies of camera are propagated away, one extra camera ref un-enregisters this), slots of y/v/ty (+0x10/+0x14),
// arg-push scheduling around the quad block (helpers for A/B and P stores: no gain), tx/ty order, s CSE (orig `fst s`).
// 2026-12-03: hoisting camera->fov / eyePosition into locals, Camera& ref, early visibility load: no swap (fov hoist 1440 bytes, worse).
// Tried before: Sub x2 via POD twin PV; Length sum order z,x,y; vw/vh/vx/vy permutations; iw/ih reorders; kEight global.
// 2026-12-05 (math.h f-wrapper sweep): sqrtf/powf/cosf/sinf over 4 sites: no gain (powf 552 bytes same, sqrtf 1441-size 1439, worse); not kept.
// 2026-12-06 (rung 10, Sonnet): 552 -> 549 by declaring tx before ty. Remaining hunks are all one cause plus its fallout:
// orig this=ebx, eye/camera temp+layer pointer=esi (ours this+layer ptr=esi, temp=ebx), which also puts `mov bl,0xd` + the
// state store inside the loop in orig. Tested, no swap: const Vec3* eye local, Camera* local, `register` on any local/param,
// hasLens/prev load order, extra dead camera->fov read. Also: moving P/A/B (or A/B, or B) into the loop body = +8 bytes (1449);
// tx/ty as const, inline (s*prev) twice (+17 bytes), v reused for s/ty, s function-level: all identical code. Orig keeps tx on the
// FP stack with `fst s` + `fld s` for ty (ours dups s); orig y at [ebp+0x14] (dt slot), v/s/ty at [ebp+0x10] (world slot), ours reversed.
// 2026-12-08 (iteration 91, ~40 compiles): 549 -> 538 bytes, 58 -> 54 insns by `a = fabsf(n.z)` before `q = eyePosition` and ty before tx
// (reverses the 12-06 tx/ty order). No gain: a after ToScreen/before Slot38, d.Length hoist, y*s/prev*s operand order, one-expression s, k local, hasLens order, const Vec3& eye, camera->hasLens direct (worse).
// 2026-12-08 follow-up (~45 more compiles): calls.py shows the same call sequence (only the ScenePoint/Vec3 operator names differ in the dump), and 1-12 Probe() calls at start/mid/loop/end change nothing (not an inline-budget gap; the 4 bytes are the register-swap fallout in the loop prologue).
// Camera* cam local (top or after prev), extra camera->hasLens in loop, SkyLayer* lay local, dead Camera* in loop, layerCount local: 544-548 (worse); fov local 1445, eye0 copy 1487, ls local 1455 (size worse).
// 2026-12-09 (iteration 107, rung 3, ~75 compiles): point/q/r/d retyped ScenePoint (the original calls the ScenePoint +/- and
// 2026-12-09 (iteration 117, rung 2b, ~45 compiles): size now 1441 = original, 538 -> 256 differing bytes, insdiff 85 -> 78 lines, by
// `double tx = s * prev;` declared after `float ty = y * s;` (tx held on the x87 stack across cos/sin; ty first, y*s operand order).
// No gain: double ty/s/cs/sn, sin before cos, tx/ty order, P declared per-iteration (insdiff 46 but +12 bytes), y2/y0 result variables,
// one-expression s, forceinline XOf/YOf store helpers for P/A/B (no call fence: frame addresses), fused phase, ar inline.
// Left: camera/this swap; orig `fst s` + ty over s's slot (ours dups s with fld st(0)); call-arg lea/push scheduling (orig after sin).
// Merge review 2026-12-09: NOT merged. The ScenePoint retype alone is worse (1437 bytes, 553 differing, insdiff 85 -> 99); the size-exact form (1441, 363 differing, 99 lines) needs the one-use `float fov = camera->fov;` local (steering). Lead: the original's extra frame slot near prev = kHalfPi / fov * w, and camera=esi / this=ebx.
// 2026-12-13 (iteration 143, rung 3b, ~80 compiles): 256 -> 92 differing bytes, insdiff 170 -> 61 lines (1441 = original), natural:
// P/A/B constructed in the loop after a `continue` for the dim layers (P before its stores, A/B after sin; the EH state 13 store
// moves into the loop, which also fixes the camera=esi/this=ebx swap and the `mov bl,0xd` placement; inside the if block they
// reshuffle the frame, +12 bytes), `s *= y` in place of ty (y gets dt's slot, cs h's slot), `Color color; color.value = ~0`
// (ctor store after `test eax,eax`). Left: color vs s tie for the camera/world slots (+1 color reference flips it: steering),
// vw/vh and point/d slot ties, n.y operand order (all spellings canonicalise), q-copy and A.x/push scheduling one x87 op early,
// state store at quad[1]. Steered `Vec2 A; A.x = ..; Vec2 B;` is 89 bytes (not kept). No gain: no e/len/px/ar/g/hit locals,
// double len, q assign forms, A/B ctor forms, viewport decl order/scope.
// Merge review 2026-12-13 (iteration 143): `s *= y` (s reused for the y half-size) is a slot steer and was NOT kept; with the plain `float ty = y * s;` the result is the same 92 differing bytes and 32 insdiff --norm lines (better than the agent's 61). `Color color; color.value = ...` kept: with `Color color(0xffffffff);` it is 99 bytes, 34 lines.
// 2026-12-14 (iteration 144, rung 3b, ~70 compiles): 92 -> 66 differing bytes, insdiff --norm 32 -> 24 lines (1441 = original), natural:
// `Vec2 half(w * 0.5f, h * 0.5f);` (constructor in place of member stores) schedules the q copy like the original (lever m).
// Left: n.y operand order (n.y *= inv, n.Y(), const float* row, double inv/len, inv inlined, n.x/n.z order: no change), A.x/push
// interleave after fsin and the quad[2] state store (A/B decl placements, A/B/P ctors, A.x-before-B, operand orders, double/float
// tx, Vec2* out: no fix; P ctor +2 bytes), slot ties color/s (s *= y steer still 66 bytes, 14 lines), point/d, vw/vh.
// 2026-12-14 (iteration 157, rung 3b, ~48 compiles): no natural gain (stays 66 bytes, 24 lines). Steered variant (saved as scratch/best_steered.cpp in workspace w4): `s *= y;` instead of `ty` (fixes the y/s/cs frame slots) plus `float& ny = n.y;` used in the length and the scale (fixes the n.y operand order) = 64 bytes, 10 insdiff lines, left: A.x/pushes one op early and the state store (quad[0] and quad[1]). A one-use `float ny = n.y` also fixes n.y but moves an earlier EH state store; any extra initialised local = 1443 bytes. Reordering A/B/sin/cos, B before A: worse or same.
// 2026-12-15 (iteration 225, 69 compiles): not count-sensitive: k = 0..63 unused typedefs at the TU top (64 compiles) and k = 1,9,17,33,50 right before the function all give 786 differing (1443 bytes); the 66 -> 786 jump of iteration 224 is structural (Vec3 = ScenePoint), not a tie. Left (insdiff --norm, 88 lines): Length sum is now x-first with z kept on the x87 stack (orig fsqrt via fstp st(3), fadd order z,y,x), s*prev operand order (fld/fmul slots swapped), tx/ty slot swap ([ebp+N] vs [ebp-N]) and the cos/sin store order around the quad temp.
// 2026-12-15 (iteration 226, ~22 compiles incl. Cast's TU): operator forms are not the lever: calls.py gives the original's call sequence exactly (0x419f00 +, 0x414330 - x2, 0x420430 k*v, all out of line, none inline). The 66-byte build comes back byte-for-byte when Vec3's user-written operator= is removed from include/vec3.h (header probe, restored): the only class-level difference from the old separate Vec3. The `r = q + sc * d` copy itself is identical either way (dword movs into r); what moves is the Length sum order and the point/d, tx/ty slot ties. void-returning operator= (probe): 786. Needs a header decision (NOTES iteration 226), no source spelling in this file found.
// 2026-12-17 (iteration 256, math-level sweep): (float)fabs for fabsf(n.z) kept (1443 -> 1441 B = original, 786 -> 79), cosf 79 -> 62, sinf 62 -> 57; sqrtf at the len site 802 (worse); powf: no change.
// 2026-12-17 (iteration 257, ~100 compiles): 57 -> 33 differing, raw insdiff 62 -> 14 lines (1441 = original). Kept: file-local Normalize(Vec3&) (n.y operand order, 57 -> 55); the y half-extent reuses v (`v = y * s`, like prev for the x scale: y dt / v-s-extent world / cs h / color camera slots as in the original, 55 -> 41); point -> sun, vw/vh -> wide/high (name-keyed equal-weight frame ties, 41 -> 37 -> 33; renames tried in NOTES iteration 257). No gain / worse: `s = y * s` / `s *= y` 54 (color/s swap camera/world), y0+y split 199, extent inlined twice 426, hit/px-py/ar/sc/len inlined 529-1026, point as a temporary 1099, const Vec3& d (breaks _$E28), Color(~0) ctor 60, color.a test, (float)vh, vw/vh declaration order or placement, unused typedefs in the function (1-3) or at file scope (1/5/17/32), quad declared after last 582, direct-init r/d, Vec2 A; Vec2 B;. Left: the (r - q).Length() sum order (without Vec3's user operator= in include/vec3.h: 27), the state-6 store one lea late after r = q + direction, the quad[1].y store scheduled after the next call's leas.
// 2026-12-20 (iteration 280, 5 compiles): behaviour fix: `150.0f / (r - q).Length()` summed x*x + (y*y + z*z) (VC6 re-associated Vec3::Length's sum in this function; resolved x87 trees), the original (x*x + y*y) + z*z: now the file-local GroupedLength(r - q), x87 events 1 -> 0, 47 -> 56 differing (1441 B; the original's loads z, y, x and x*x first: the unparenthesised form's schedule at Vec3::Length's exact users, so this function's re-association has another cause, not found). Parentheses in Vec3::Length itself break 14 exact users (10 files, NOTES iteration 280); the pair's operand order and z*z first give the same bytes.
// 2026-12-21 (iteration 284, ~16 compiles, 56 unchanged, raw 48): WHY VC6 regroups the length only here: the function's one use of
// Vec3's user-written operator= (`r = q + sc * d`). Header probe (include/vec3.h without operator=, restored byte-identical): the plain
// `(r - q).Length()` then gives the original's (x*x + y*y) + z*z with its z, y, x loads, x87check 0 regrouped, 41 differing; a scratch
// probe that keeps the operator but drops its use (the result in a new local, not kept: other code) is not regrouped either. The same
// Length on an operator- temporary keeps the written order in the exact SingleRace::Slot6 0x480ce0 (src/unk_4807d0.cpp). So
// GroupedLength stays (behaviour) until the include/ owner decides operator= (iteration 226 lead); with it removed GroupedLength can go.
// Not kept: `(float)sqrt((r - q).SquaredLength())` (regrouped, 767), a named len (regrouped), GroupedLength as `float s = x*x + y*y;
// return sqrt(s + z*z)` (804) or on float copies z, y, x (761), Normalize's sum written x, y, z (Length still regrouped), 1-5 typedefs
// before the function (no change), renames y -> aspect / ey / sy, ty -> hy / ey, cs -> co, v -> alpha, s -> size (identical: the
// y / v-s-ty / cs slot hunks are not name-keyed ties).
// 2026-12-21 (iteration 285, ~8 compiles, nothing kept, 56 unchanged): Vec3's user-written operator= STAYS (include/vec3.h): a count-neutral
// full run without it breaks 41 exact functions (NOTES iteration 285), so GroupedLength stays as the behaviour fix. With the operator kept:
// the plain `(r - q).Length()` is 47 differing but regrouped ((y*y + z*z) + x*x, the original (x*x + y*y) + z*z); a new local
// `Vec3 end = q + sc * d` for the trace end is not regrouped but 1421 B / 874 (the original copies the + result into r's slot
// -0x7c: an assignment); operator= declared const-returning or __forceinline: 47, still regrouped.
// 2026-12-22 (iteration 295, ~16 compiles, nothing kept, 56 unchanged): EH data equal (ehcheck same structure). The first hunk is the
// state-6 store scheduled after the `lea` of q for `r - q` (the original stores it first): scheduling; the temporaries live as in the
// original (state 7 = d, state 8 = the (r - q) temporary, never stored because no call runs while it is alive, its slot -0xdc reused
// by the `sc * d` temporary). Operand-order rule (NOTES iteration 293): the only x87 hunk is the length. With Vec3::Length VC6 sorts
// the sum to (y*y + z*z) + x*x whatever the written order (4 orders of the three terms: identical), i.e. x ranks below y / z, and
// GroupedLength's explicit (x*x + y*y) + z*z loads y, x, z where the original loads z, y, x; a file-local
// SetV(Vec3&, const Vec3&) copy for `r = q + sc * d` (fields x, y, z or z, y, x) regroups the same, so an inline member-wise copy of
// the returned temporary is the trigger (the implicit struct copy of iteration 284's header probe is not). No gain: X() / Y() / Z()
// or xx / yy / zz locals in GroupedLength (1455 / 1439 B, ~800), const d / const q (identical), ty after sn (114: cs then takes the
// original's -0x14 and ty s's slot, but ty's code moves), ty inlined twice as (y * s) (1438 / 427). Left as before: the length
// (include/vec3.h's user operator=), the state-6 schedule, the loop slots (the `v = y * s` reuse is steering), the quad[1].y store.
// 2026-12-22 (iteration 296, ~10 compiles, nothing kept, 56 unchanged): which copy disturbs the length (probes with the plain
// `(r - q).Length()`, file-local helpers, header restored byte-identical after each): `r = q + sc * d` as a memcpy block copy gives the
// original's length code exactly (z, y, x loads, (x*x + y*y) + z*z; 41 differing, as iteration 284's header probe), and so does a
// copy through the copy constructor (placement new, probe only: 1448 B for its null test), while every assignment-operator form
// regroups: Vec3::operator= returning void (47), `r = Vec3(q + sc * d)` (47), `&(r = q + sc * d)` as TraceRay's argument (1445 B, an
// extra EH state); operator=(Vec3) by value fixes the length but changes the copy (1440 B / 831). So the trigger is the user operator=
// itself, not a member-wise copy (the copy constructor's identical field copies do not regroup: NOTES 295 point 3, c9). Read-side /
// write-side split helpers through float[3] arrays: 1471 B, not informative. Left as before.
// 2026-12-22 (iteration 305, scheduler replay, hooks 1073af90 / 1073b669): both scheduling hunks are positions of the 81-entry windows. sqrtf in Normalize moves
// the first (kept). The loop's window needs one x87 entry fewer: (float)cos beside sinf gives 29 differing bytes, but no exact function mixes the two
// for one angle and the consistent pairs are worse (insdiff lines with sqrtf: cosf / sinf 56, cos / sinf 46, cos / sin 60), so not kept: the
// original has one entry fewer somewhere else in that window. Also open: the length sum (operator=, above) and the tx / ty / cs slot ties.
// 2026-12-23 (iteration 324, traced slot candidates, ~50 forms, 49 unchanged): y has 4 references and takes +0x10; s, cs, ty have 3
// each (the two statements of s are folded into one definition). The original's slots (s / v / ty at +0x10, y at +0x14, cs at -0x14)
// follow if s is counted 4 times and before y. Declaration scope, statement splits and operand swaps do not change the count.
void Sky::Update(SkyDevice* device, Camera* camera, SkyWorld* world, float dt)
{
    int hasLens = camera->hasPrevious;
    float prev = visibility;
    visibility = 0.0f;
    Vec4 clip;
    if (layerCount == 0) {
        return;
    }
    device->Slot44(1);
#if 0 // 2026-12-17 (iteration 257): renamed point -> sun (the projected sun position). VC6 breaks the equal-weight frame tie
      // between this local and d by the names (pos/point/zz/dir keep it swapped, p/sun give the original's slots). Old lines:
    Vec3 point = direction + camera->world.translation();
    device->Project(&clip, point);
#endif
    Vec3 sun = direction + camera->world.translation();
    device->Project(&clip, sun);
    if (clip.z <= 0.0f) {
        return;
    }
    Vec3 n(clip.x, clip.y, clip.w);
#if 0 // 2026-12-17 (iteration 257): the file-local Normalize helper (n.y operand order). Old lines:
    float len = (float)sqrt(n.z * n.z + n.x * n.x + n.y * n.y);
    float inv = 1.0f / len;
    n.x = inv * n.x;
    n.y = n.y * inv;
    n.z = inv * n.z;
#endif
    Normalize(n);
    device->ToScreen(&clip);
    int iw = device->width;
    float w = (float)iw;
    int ih = device->height;
    float h = (float)ih;
    Vec2 half(w * 0.5f, h * 0.5f);
    Vec2 corner;
    corner.x = clip.x - half.x;
    corner.y = clip.y - half.y;
#if 0 // 2026-12-17 (iteration 256, math-level sweep): back to (float)fabs (fabsf spills): 1443 -> 1441 B (= original), 786 -> 79 differing. Old line:
    float a = fabsf(n.z);
#endif
    float a = (float)fabs(n.z);
    Vec3 q = camera->world.translation();
    Vec3 r = q + direction;
    Vec3 d = r - q;
#if 0 // 2026-12-20 (iteration 280): behaviour fix, the original's (x*x + y*y) + z*z (GroupedLength above). Old line:
    float sc = 150.0f / (r - q).Length();
#endif
    float sc = 150.0f / GroupedLength(r - q);
    r = q + sc * d;
    float hit = TraceRay(world, &q, &r);
    float t = 1.0f - hit;
    if (hasLens && t < prev) {
        float lim = prev - kEight * dt;
        if (t < lim) {
            t = lim;
        }
    }
    visibility = t;
    if (t <= 0.0f) {
        return;
    }
    float g = 1.0f - a;
    device->Slot38(0);
    prev = kHalfPi / (camera->fov) * w;
    float y = ((SkyDevice*)DAT_0056b0ac)->GetAspect() * prev;
#if 0 // 2026-12-17 (iteration 257): vw/vh renamed wide/high: the same name-keyed frame tie (vw/vh, width/height, viewW/viewH,
      // screenW/screenH, portW/portH, cx/cy, w0/h0 keep the two slots swapped; wide/high give the original's). Old lines:
    int vx, vy, vw, vh;
    ((SkyDevice*)DAT_0056b0ac)->GetViewport(&vx, &vy, &vw, &vh);
    float ar = w / h;
    y = (float)vw / vh / ar * y;
#endif
    int vx, vy, wide, high;
    ((SkyDevice*)DAT_0056b0ac)->GetViewport(&vx, &vy, &wide, &high);
    float ar = w / h;
    y = (float)wide / high / ar * y;
    float px = clip.x / w;
    float py = clip.y / h;
    float phase = (px + py) * 3.1415927f;
    Vec2 quad[4];
    int last = layerCount - 1;
    if (!(DAT_00501428 && DAT_0050142c) && last > 1) {
        last = 1;
    }
    Color color;
    color.value = 0xffffffff;
    for (int i = last; i >= 0; i--) {
        SkyLayer* l = &layers[i];
        float e = l->params[SkyParams::AlphaExponent];
        float v = (float)pow(a, e) * t * 255.0f;
        int c = FloatToInt(v);
        color.a = color.b = color.g = color.r = (BYTE)c;
        if ((BYTE)c <= 2) {
            continue;
        }
        float s = g * l->params[SkyParams::OffsetGain] + 1.0f;
        s = s * l->params[SkyParams::Scale] * 0.5f;
        // tx stays on the x87 stack across cos/sin, so it is a double.
        double tx = s * prev;
        // 2026-12-17 (iteration 257 merge): reusing v for the y half-extent (`v = y * s`, A.y/B.y reading v) gives the original's
        // loop frame (55 -> 41 before the renames) but was NOT merged: a variable reused for a second meaning only for bytes is
        // steering (as iteration 143's `s *= y`), allowed only once the function goes exact. Variant kept in NOTES iteration 257.
        float ty = y * s;
        Vec2 P;
        P.x = corner.x * l->params[SkyParams::Parallax] + half.x;
        P.y = corner.y * l->params[SkyParams::Parallax] + half.y;
        float ang = phase * l->params[SkyParams::RotationGain];
#if 0 // 2026-12-17 (iteration 256, math-level sweep): cosf: 79 -> 62 differing. Old line:
        float cs = (float)cos(ang);
#endif
        float cs = cosf(ang);
#if 0 // 2026-12-17 (iteration 256, math-level sweep): sinf: 62 -> 57 differing. Old line:
        float sn = (float)sin(ang);
#endif
        float sn = sinf(ang);
        Vec2 A, B;
        A.x = cs * tx;
        A.y = sn * ty;
        B.x = -(sn * tx);
        B.y = cs * ty;
        quad[0] = P - A - B;
        quad[1] = P + A - B;
        quad[2] = P + A + B;
        quad[3] = P - A + B;
        device->SetTexture(l);
        device->DrawRect(quad, color, 1.0f, 1.0f);
    }
}

// Module end: the STL header statics guard and its atexit registration (the stub of this file).

// FUNCTION: RALLYTROPHY 0x476460
// SYMBOL: _$E28
typedef void Generated_476460();

// FUNCTION: RALLYTROPHY 0x476480
// SYMBOL: _$E27
typedef void Generated_476480();
