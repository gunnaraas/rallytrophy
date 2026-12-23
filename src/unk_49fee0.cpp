// AI driver, part 2 (0x49fee0-0x4a14af): opponent scan and obstacle geometry.
// Obstacles are the other cars in front of this driver; see analysis/range-49b630.md section 4.
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "scene_object.h"
#include <math.h>

extern int DAT_0050132c;               // difficulty class
extern float DAT_00500e98;             // base avoidance distance
extern float DAT_004e134c;
extern float DAT_004e1348;
extern "C" void* dat_004de1d8;
extern "C" void fun_0049ffa0();
extern "C" void fun_004a0420();
// 2026-12-04 (rung 10): EXACT. Two plain-code levers, no steering: (1) the corner loop as float if/else stores
// through the indexed `ob->corners[n].x` (no Pod ints, no corner pointer): VC6 copies the floats with mov and builds
// the original's .y-based induction pointer ((3n + 0x18) * 4) itself; (2) the transform loop as a plain
// `for (i = 0; i < 8; i++)` with `Vec3* pos = &src->position;` read after the transform (VC6 makes the ebx=8
// down-counter; the pos local gives the original's fld p / fadd pos operand order, += vs written-out adds no effect).

// 2026-12-15 (iteration 231): RotMatrix retired: 0x4b5760 is RawMatrix::FromAxisAngle (include/unk_46c2c0.h; RawMatrix derives from SceneTransform, so `unkd4 * rot` is Vec3::operator*(const SceneTransform&) without a cast). Old text:
#if 0
// A rotation about an axis (0x4b5760); applied to a Vec3 by Vec3::operator* (0x4b5850).
struct RotMatrix {
    RotMatrix() {}
    void Set(const Vec3* axis, float angle); // 0x4b5760
    ~RotMatrix() {}
    float m[16];
};
#endif
// 2026-12-15 (iteration 230): MulPod / MulThis retired: 0x4b5850 is the real Vec3::operator*(const SceneTransform&); FUN_004a0420 writes
// `dir = (const Vec3&)unkd4 * (const SceneTransform&)rot;` (exact, EH map identical). Old text:
#if 0
// Result of the out-of-line 0x4b5850 Vec3 * RotMatrix (plain struct: no unwind state) and its thiscall view.
struct MulPod { float x, y, z; };
struct MulThis { MulPod* Mul(MulPod* out, const RotMatrix* m) const; };
#endif


// FUNCTION: RALLYTROPHY 0x49fee0
// Flattened velocity is a copy-constructed Vec3 with y cleared afterwards (`Vec3 v(*(Vec3*)&body->vx); v.y = 0;`),
// tested via v.Length(). Keep `Car* car` / `AiBody* body` as two named locals and `unk110 = 0` before the copy.
// 2026-12-15 (iteration 243): `body` is the real CarBody (Car::body, no cast) and the copy reads body->vel (Vec3 at 0x1cc); still exact.
// History: analysis/history/unk_49fee0.md
void AIDriver::CheckObstacles()
{
    unkb0 = unk110;
    Car* car = player->car;
    CarBody* body = car->body;
    unk110 = 0;
    Vec3 v(body->vel);
    v.y = 0;
    if (v.Length() > DAT_004e134c) {
        ScanObstacles();
        if (obstacleCount)
            FUN_004a0420();
        else
            unk164 = 0;
    }
}

// A copy of a vector with y cleared (an inline helper in the original).
static inline Vec3 Flat(const Vec3& v)
{
    return Vec3(v.x, 0, v.z);
}

// Plain result of the out-of-line 0x414330 subtraction (no destructor, so no unwind state) and a thiscall view of it.
// 2026-12-15 (iteration 230): SubPod / SubThis retired: 0x414330 is the real Vec3::operator-. FUN_004a0420 writes
// `Vec3 rs = (const Vec3&)obstacles[i].unk0 - car->body->position;` (a named loop-local Vec3, no call while it is alive: exact, ehcheck
// identical), so the plain result struct was never needed there; ScanObstacles already used the Vec3 operators. Old text:
#if 0
// SubPod rs; // loop-local: shares its frame slot with the `up` axes below (old FUN_004a0420 line, 2026-12-15 iteration 230)
struct SubPod { float x, y, z; };
struct SubThis { SubPod* Sub(SubPod* out, const SubThis* o) const; }; // 0x414330, returns out
#endif

// A Vec3 with a field-wise assignment (the original's Vec3 assignment: VC6 drops a dead component copy).
struct AVec3 : Vec3 {
    AVec3& operator=(const Vec3& o)
    {
        x = o.x;
        y = o.y;
        z = o.z;
        return *this;
    }
};

// Scales v to unit length (an inline helper in the original: the inverse is formed once, then x, y, z).
static inline void Normalize(Vec3& v)
{
    float inv = 1.0f / v.Length();
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
}

// ScenePoint view of a Vec3 (the decomp keeps two vector classes the original probably had as one).
static inline const ScenePoint& SP(const Vec3& v) { return v; }

// The speed of a car along a forward axis, 0 while the car is at rest (both speed tests of ScanObstacles).
// 2026-12-19 (iteration 277): reads the body through the car (`car->body->vel`), not through ScanObstacles' ownBody / ocb
// locals: with the locals, VC6 shares the address &ownBody->vel between r3's operator+ argument and the dot product
// (`lea ecx,[ebp+0x1cc]` ... `fmul [ecx]`, 2 bytes) and rotates the call-argument registers after the `diff` call; the
// original has neither (518 -> 197 differing).
static inline float ForwardSpeed(const Vec3& fwd, Car* car)
{
    float s = 0;
    if (car->body->vel.x * car->body->vel.x + car->body->vel.y * car->body->vel.y + car->body->vel.z * car->body->vel.z > 0.0f) {
        s = fwd.y * car->body->vel.y;
        s = fwd.z * car->body->vel.z + s;
        s = fwd.x * car->body->vel.x + s;
    }
    return s;
}

// NONMATCHING: RALLYTROPHY 0x49ffa0
// 2026-12-23 (iteration 332, 58 variants, code unchanged: 1142 / 183). The success arm as an inline helper (Obstacle pointer or index, CarBody) does
// not move the argument registers after `diff`. With the zero through the array (`self->obstacles[i].unk0.y = 0`, the rest through `ob`) it has the dead
// y copy and two separate exits without the v4 / ForwardSpeed changes of iteration 328: 1147 B / 178, x87check 0 differing, cursor based at +4 (original
// +8), more raw lines than now: not kept (mixed spelling), analysis/leads/scanobstacles_332_fill.patch. The same helper all through `ob`: 1142 / 172, no
// y copy, more raw lines. r3 and v4 both through oc->body with ocb declared after v4: 223.
// 2026-12-23 (iteration 326, 49 variants, nothing kept, 183): accessors for car->body / body->position / body->vel at every read, crossed with five
// spellings of the unk0 copy and obstacles[i] everywhere: all further off. obstacles[i] everywhere bases the cursor at +4 and drops the dead y copy.
// 2026-12-09 (iteration 106, rung 3, ~20 compiles): zero-fold lever does not apply here: the original already keeps diff.y * forward.y
// and drops rel.y in Length(), as ours does (checked in the listings). Tried: ob declared inside the branch (92 lines), diff = rel copy
// (137), ownFwd after unkbc (92), no gain over 90 (insdiff --norm, 1142 of 1149 B).
// 2026-12-08 (iteration 94, ~55 compiles): rel/r3/v4/diff retyped ScenePoint (SP() cast helper): calls.py now equals the
// original (0x414330 x4, 0x419f00 x3, same relocation targets), but size stays 1142 and the raw diff 507 (the Vec3 operators
// gave the same stream shape). Tried, no gain: ownVel/ownFwd/otherFwd as ScenePoint; `ob` declared at five other places;
// obstacles[i] spelling for single stores (else exits, valid, y=0: 1133-1140 B, worse); distance as double / inline sqrt /
// two Length() calls / flipped && order (fld st(0)+fcomp stays); ScenePoint assign into ob->unk0 (1116 B). The dead unk0.y copy
// IS kept by `{ float* py = &ob->unk0.y; *py = 0; }` (or int/ref forms of the zero store), but then VC6 merges the two
// valid = 0 exits (jne to the shared else, 1134 B) in every spelling tried (idx/ptr/int exits, flipped or ! <= conditions).
// Remaining gap lives after 0x2db: dead y copy (6 B) + ob base +4 vs +8 + the ownBody->vx lea CSE.
// 2026-12-06 (rung 10, new hypotheses): 1142 -> 1142 bytes, 931 -> 507 differing bytes. Plain code now: the out-of-line
// Vec3 operator- / operator+ (0x414330 / 0x419f00) return Vec3 by value (`rel = a - b;`, `Vec3 diff = a - b;`
// constructed in place at the original's 0x58 slot: the EH states 4,5,6,7,8,6,9,10 and the 0xc0 frame stay exact
// without SubPod/SubP), the normalise is an inline Normalize(dir) of `Vec3 dir(forward)`, `AiBody* ocb` declared just
// before v4 (this in edi, oc/ocb in esi as the original), along before otherFwd, unk554 = 0 before ownVel, the
// distance test one `&&` condition (the original's shared else), and 0x4a1390 is an AIDriver member (ecx = this at the
// call). rel/r3/v4 are file-local AVec3 (field-wise operator=): VC6 then drops their dead y copy as the original (the same
// operator= on Vec3 in unk_481390.h breaks ModelObject::CheckTriangles 0x4a7920, so it stays local; without it 1160 B).
// Left (size 7 under): ob strength-reduction base +4 vs +8 and the kept dead `unk0.y` copy (writing the y = 0 through
// `obstacles[i].` gives both, but VC6 then merges the speed-fail else: 1133 B), `lea ecx,[ebp+0x1cc]` CSE of the own
// velocity, ownFwd/otherFwd copy order (x,z,y in the original), `fld st(0); fcomp` vs fcom on the distance.
// 2026-11-18 (not kept, two rounds): call sequences already equal (calls.py: 7 calls each side). dir normalise as `float dx = forward.x; ... double dl = sqrt(dir.z*dir.z + dir.y*dir.y + dx*dx); float inv = (float)(DAT_004e1348 / dl);` clears the first sqrt hunk (norm 365 -> 364, raw 420 unchanged). Second Sub result used in place (`dq->y = 0`, no Vec3 diff) + otherFwd declared after `along`: norm 314 but raw 421 and size 1142 -> 1105 (orig 1149), rejected. Open lead: `t0.y = 0` with direct t0 reads gives raw 412 but swaps this/ocb (esi/edi). Original has a 10-insn block at 0x4a0111 (reloads oc->body, a +/Sub pair) and a 4-insn block at 0x4a0183 that ours folds away.
// 2026-11-18 (ws4, 30 compiles; raw counted as +/- lines of insdiff, base 294/norm 268, 1142 B): (a) kept: norm 266, raw 294, 1142 B. (a)+(b) (t0.y=0, direct t0 reads): frame 0xc0 exact but 1121 B, raw 309/norm 329, this=esi/oc=edi. Swap is cured NOT by extra oc uses/ocb hoist/own-position local/ocb first (all still swapped) but by cutting this uses: cache forward.x/y/z into locals fx,fy,fz at loop top (dir and along read them): this=edi, norm 275, raw 299, 1116 B; plus obstacles[i] indexing instead of ob++ (strength-reduced pointer, base +4, original +8): raw 287, norm 233, 1109 B (best; not kept, size 40 under). Original ob pointer is this+0x1b0 (=&obstacles[0]+8), keeps the dead unk0.y store; ours drops it. Not kept: size further from 1149.
// 2026-11-04 (ws-I): EH map now exact (states 4,5,6,7,8,6,9,10 as the original). Cause: the out-of-line Sub (0x414330) returns a plain struct (SubPod, no unwind state) read through the returned pointer; rel/r3/v4 are three function-scope Vec3 declared before ownVel (states 0-2), dir/diff in-loop, `other` is re-derived from the Car pointer (oc->body) at every use. Left: this in esi vs edi, frame 0xc4 vs 0xc0.
// Tried 2026-10-30 night: ~25 variants; 215->170 insns by declaring rel/diff Vec3 outside the loop (assigned per pass) and copying forward into dir field by field; original still has frame 0xc0 (ours 0xd8), EH state 4 before the loop and this in edi/i in ecx with the dir inverse sharing i's slot.
// Tried 2026-11-01: ~18 more variants (dir/r3/v4/otherFwd hoisted out of the loop, extra dummy Vec3, int i, double length, result=0); only hoisting otherFwd up to after 'other' helped, 170->168; still frame 0xd8 vs 0xc0 and EH state 3 vs 4 at loop entry.
// 2026-11-15 (r15): 206 -> 142 insns differ, 1146 -> 1142 bytes: `diff` is the out-of-line Sub result (plain SubPod t0, no volatile y read) copied into a Vec3 diff (x,0,z); oc->body cached in a local after the Subs; this now in edi as the original. Left: frame/slots (0xe4 vs 0xc0), ownVel/ownFwd store schedule, ob base +0x1a8 vs original +0x1b0.
// Logic complete (1110 vs 1149 bytes). The original has four Vec3 objects (EH state 4) alive before the loop and
// reads the results of the out-of-line Vec3 +/- (0x419f00/0x414330) straight from the returned pointers; the
// build's temporaries, EH state numbers and register allocation (original: this in edi) differ.
// 2026-12-13 (iteration 134, rung 3b, ~45 compiles): not exact. Found: (1) calling ((Vec3&)rel).Length() twice instead of the `distance` local gives the original `fcom` (no fld st(0)): insdiff --norm 90 -> 87 but raw 507 -> 575, 1140 B (not kept). (2) the lea [ebp+0x1cc] CSE of &ownBody->vx (call arg) that turns later vx reads into [ecx] is cut by reading `((AiBody*)ownCar->body)->vx` in the ownSpeed dot product only (steering): with (1) norm 82, raw 320, 1142 B (saved in scratch/best_steered_320raw_82norm.cpp). Tried, no gain: own->vx spellings, speed block moved earlier (worse), ForwardSpeed inline helper (1116 B), reload of vy/vz (no-op), test reads reloaded (worse), unk0.z/x/y store orders, py/volatile y store (kept dead copy but merges the valid=0 exits, 1134 B). Left: call-arg scratch regs (eax/ecx vs ecx/edx, lever l), otherFwd/ownFwd copy schedule, ob base +4 vs +8 with the dead unk0.y copy.
// 2026-12-14 (iteration 150, rung 3b, ~30 compiles): ownFwd/otherFwd copied field by field (x, y, z; the Vec3 copy constructor schedules differently): 1142 -> 1146 B, insdiff --norm 90 -> 72, raw 507 -> 520 (shifted offsets; ownFwd alone: 1142 B, norm 86, raw 471). Tried, no gain: double ownSpeed/otherSpeed/along (worse), ownVel field-wise, ownVel/ownFwd swapped, unk554 after ownVel, otherFwd after the ownSpeed block (182), Vec3Slot struct copies for unk0 (1157 B), unk40 (86), unk4c (90, 1135 B). Left: lea [ebp+0x1cc] CSE, call-arg scratch regs, fld st(0)+fcomp vs fcom, ob base +4 vs +8.
// 2026-12-14 (iteration 158, rung 3b, ~35 compiles): ownFwd copied x, z, y (the original's order): raw 524 -> 520 differing bytes, 1146 B, norm 72 (otherFwd permutations: no change; ownFwd/unk0 other orders: no gain, unk0 with y copied last drops the dead copy: 1133 B). Not kept (scratch/v_a.cpp): two `((Vec3&)rel).Length()` calls instead of `distance` give the original's fcom (norm 69) but 1144 B, raw 527; dead unk0.y copy via py/ref/int/idx forms again merges the exits (1136 B, norm 82); own-> instead of ownBody-> in r3/v4/speed worse. Left: lea [ebp+0x1cc] CSE, call-arg scratch regs, dead unk0.y copy, ob base +4 vs +8.
// 2026-12-14 (iteration 163, rung 3b, ~21 compiles): no gain, 1146 B / raw 520 / norm 72 unchanged. Tried: otherFwd copy z,y order (521), ownFwd copied at loop top (1160 B), speed blocks swapped (1124 B), otherFwd declared at otherSpeed (raw 503 but norm 182, 1142 B), unk40 store permutations (210: 1143 B raw 515 norm 81; others no change), own-> in r3 only (norm 61 but 1159 B raw 950; adding own-> to v4/diff worse), ownBody vx via SP(Vec3*)/ownCar->body respellings (no change), dropping the dead ownVel local (1113 B). Left: lea CSE of own vx, call-arg scratch regs, fcom, dead unk0.y copy, ob base +4 vs +8.
// 2026-12-15 (iteration 242, ~30 compiles): the bodies are the real CarBody (Car::body) instead of the AiBody view: position,
// vel (Vec3 at 0x1cc) and the forward row local.m[8..10]; bytes unchanged (520), only BuildObstacleCorners still takes the AiBody
// view (header: its parameter should become CarBody*, boxMin/boxMax = the 0xa0/0xac bounds, matrix = local). `obstacleCount = 0`
// before the ownCar/own loads: the original's store order of the first hunk (520 -> 511, 1146 B). Tried: `ob->unk0 = position`
// (same as field-wise); `obstacles[i].unk0 = ...` / `ob->unk0 = ...; obstacles[i].unk0.y = 0;` / field-wise + obstacles[i] y=0:
// the original's ob base +8 and the kept dead y copy, but the two valid = 0 exits merge (1138-1139 B) in every exit form tried
// (obstacles[i]/ob mixes per exit, all-obstacles[i] 1140 B, success-only obstacles[i], `if (!(own > other) && unk164 != 1)
// {...; continue;}`, outer early continue); obstacleCount = 0 after ownVel (525); vel.SquaredLength() or a `const Vec3&` for the
// speed test (1127 B, 926). Left: call-arg scratch regs of the operator calls, lea [ebp+0x1cc] CSE, fld st(0)+fcomp vs fcom,
// dead unk0.y copy + ob base +4 vs +8 (the u3 form above, if the exits can be kept apart).
// 2026-12-15 (iteration 243, ~12 compiles): BuildObstacleCorners takes the CarBody (no `(AiBody*)ocb` cast; bytes unchanged, 511).
// The u3 form (`ob->unk0 = ocb->position; obstacles[i].unk0.y = 0;`) again: 1139 B / 505, exits merged; with it, no change from
// the six unk4c store orders (the scheduler restores one order), the y = 0 store after `side = 0`, nor from one combined
// `along && distance && (own > other || unk164 == 1)` condition (1138 B / 507, one exit). The merged exit is a register tie: the
// original's two exits load ob into ecx (exit 1, after the `cmp [edi+0x164],ecx` with ecx = 1) and eax (exit 2), so they differ.
// 2026-12-17 (iteration 255, ~8 compiles): no gain (1146 / 1149, 511). The first hunk (`lea eax,[edi+0x1b0]`, ours 0x1ac) is the ob induction
// pointer's base field (original &obstacles[0].unk0.z, ours .y; Obstacle and AIDriver::obstacles 0x1a8 are typed right: valid +0x14 matches at
// every exit), i.e. the dead unk0.y copy again. Second hunk family mapped: from the operator+ call at 0x4a00a5 on, the call-argument scratch
// registers are rotated one step (original ecx/edx, eax/edx, ecx/edx where ours has eax/ecx, edx/eax, eax/ecx) although every instruction before
// is identical: one int temp more (or less) between the `diff` call and r3's first operator+ in the original's IL. Tried: diff.y = 0 after r3
// (1158 B / 950), `ScenePoint& diff = a - b;` (same 511 but the TU's static-init symbols renumber: _$E22 missing, rejected), `Vec3& p = ob->unk0;
// p = ocb->position; ob->unk0.y = 0;` (keeps the dead y copy, exits merge again: 1138 B / 515), u3 form listing read (both exits merged into one
// edx block; its success block also loads unk4c / unk40 in another register order than the original's eax, ecx, edx rotation).
// 2026-12-18 (iteration 269, ~12 compiles): the distance test is two `rel.Length()` calls in the condition instead of the named
// `distance` local: VC6 forms one sqrt (a CSE) and keeps it on the x87 stack with `fcom` / `fcomp`, the original's block (no `fld st(0)`;
// lever (b) of iterations 264-268: a CSE temp and a named local are treated differently). Raw insdiff 126 -> 119 -/+ lines and the
// whole distance block is the original's; 1146 -> 1144 B, so the positional count rises 511 -> 518 (iterations 134 / 158 measured
// it against bytes only and did not keep it). Same behaviour (one sqrt either way). Tried, no gain: `CarBody* ocb` before r3 with
// r3 on ocb (562 / 107 insns), ocb after diff (748), direct-initialised diff (identical), rel on `own` (965); the u3 form
// (`ob->unk0 = ocb->position; obstacles[i].unk0.y = 0;`) with the two Length() calls: 1137 B / 517, exits still merged, and the
// call-argument register rotation after the `diff` call is unchanged by it (the +8 ob base and the dead y copy do not shift it).
// 2026-12-19 (iteration 277, ~70 compiles): 518 -> 193 differing, 1144 -> 1142 B (original 1149), raw insdiff -/+ lines 119 -> 82. Both
// speed tests are ForwardSpeed(fwd, car) calls (a file-local inline helper reading `car->body->vel`, not the loop's ownBody / ocb
// locals). Cause found by probes: the address &ownBody->vel of r3's operator+ argument formed one CSE web with the ownSpeed dot
// product (`lea ecx,[ebp+0x1cc]` ... `fmul [ecx]`, the "lea CSE" of the notes above) and that web rotated the call-argument registers
// after the `diff` call (`lea eax/ecx` where the original has ecx/edx). r3 removed (probe): no lea. The original's code has no such
// web, so its speed tests do not read vel through the same expressions as r3 / v4: through `ownCar->body->` / `oc->body->` written
// out (identical bytes to the helper) or the helper; through ocb or the ownBody local (as before) or a helper taking the CarBody*
// (518), a helper with a `CarBody* b = car->body` local (630), only the own block via the car (630), the other car via
// `listeners[i]->car->body` (709, 1225 B), r3 on ocb with ocb declared before it (261), v4 on oc->body (237), a helper taking
// `const Vec3& vel` (523: the whole own body pointer becomes &vel, `add ebp,0x1cc`), the x term via vel.X() / vel[0] (460 / 518),
// two-return or if/else helper bodies (916). Then otherFwd stored z, y, x (was x, y, z): the original's loads x, z, y and
// registers (197 -> 193; x,z,y / z,x,y / y,x,z 197-199). Not a symbol-count tie (1-48 typedefs before the function: identical).
// No gain on top: `ob->unk0 = ocb->position` (identical), the u3 dead-y-copy forms (`obstacles[i].unk0.y = 0`, with obstacles[i]
// exits, ob declared in the success arm: 1134-1135 B / 219-225, the two valid = 0 exits still merge), `float ownSpeed; ownSpeed =`
// and `ownSpeed = unk568 = ...` (identical). Left: the argument registers of r3's oc sum and of v4's operator+ / operator- calls
// (the original does not reuse the register it just pushed for the result-temp address), v4's copy registers, unk568's int-copy
// register (eax), the dead unk0.y copy with the +8 ob base and the separate exits.
// 2026-12-20 (iteration 281, ~6 compiles): no kept change (1142 / 193, raw 82). The u3 form (`obstacles[i].unk0.y = 0`) read again
// (1135 B / 221 / 91 lines): the merge of the two valid = 0 exits is late cross-jumping of identical code (both exits load the cursor
// into edx there; the original's exit B uses ecx, freed by the constant-1 CSE), after which the success block becomes the fallthrough;
// so the u3 blocker is the same register-choice rotation as r3 / v4 / unk568, not a block-order effect. Tried: an inline
// `ScenePoint Ahead(CarBody*)` (position + vel) for r3's two sums and v4 (1119 B / 709 / 210: by-value returns add temporaries),
// ownSpeed / otherSpeed declared at the top of the loop body and assigned later (identical). x87check --sym --resolve --locals:
// 0 differing events (no hidden re-association). Left as iteration 277.
// 2026-12-21 (iteration 284, AI vector types): 1142 / 193 unchanged (bytes and relocation targets identical) with forward a Vec3
// (`Vec3 dir(forward)`, cast retired).
// 2026-12-22 (iteration 308): 193 -> 191 differing, 1142 B unchanged. `Obstacle* ob` declared in the success arm and the two
// failure exits written `obstacles[i].valid = 0`: the cursor is now based at obstacles[i] + 8 (`lea eax,[edi+0x1b0]`) as in the original,
// and the exits stay separate. Previous lines: commit a913c86d. Measured with it: `continue` against nested if / else on both tests (all
// four combinations) compiles to identical code. Every spelling that keeps the dead unk0.y copy (the 6 of the 7 missing bytes) still
// merges the two exits (1134 B): both load the cursor into edx; the original has ecx and eax.
// 2026-12-23 (iteration 315, code unchanged): the listing has no stack temporary at the unk0 copy: x, y, z are int moves
// straight from position into the cursor, then y = 0 through the same cursor. Not found: a source form that keeps the y copy
// and separate exits (block copy goes through a pointer register; inline ZeroY helpers drop the copy again).
// 2026-12-23 (iteration 320): 191 -> 183 (1142 B): `along` as one expression. The 7 missing bytes are the dead y copy of ob->unk0
// alone (original: load and store of position.y, 6 bytes, and x stored as [ebx-8], 3 bytes against ours [eax], 2). Tried, no dead copy:
// copy by Vec3 operator=, field-wise, by operator[] or through a Vec3&, with the zero by .y or operator[] (25 pairs). The argument
// registers after the `diff` call did not move with ownBody / ocb / oc respellings or SquaredLength() / Length() in ForwardSpeed.
// 2026-12-23 (iteration 328, 60 variants, code unchanged: 1142 / 183). Traced: the registers after `diff` are scratch picks, which turn only for temps of
// one block. Ours shares &oc->body->vel (r3) with ForwardSpeed's vel.x read and &ocb->vel (v4) with unk40.x, so both are coloured webs (eax) and do not
// turn; in the original both are scratch picks. Also there r3 takes &position before the by-value argument is pushed, v4 after it. Conditions: neither
// address shared across blocks, and the body web above `this` (computed: 846 against 860 with v4 read through oc->body and the y copy kept).
// Leads, not kept: ForwardSpeed taking the CarBody and one `body` local in the success arm: 167; the same with `obstacles[i].unk0.y = 0`: 1147 B / 173,
// the first form that has the dead y copy and still two separate exits (its cursor is based at +4). Both need v4 to mix oc->body and ocb.
void AIDriver::ScanObstacles()
{
    ScenePoint rel;
    ScenePoint r3;
    ScenePoint v4;
    obstacleCount = 0;
    Car* ownCar = player->car;
    CarBody* own = ownCar->body;
    Vec3 ownVel(own->vel);
    ownVel.y = 0;
    Vec3 ownFwd;
    ownFwd.x = own->local.m[8];
    ownFwd.z = own->local.m[10];
    ownFwd.y = own->local.m[9];
    unkbc = 0;
    for (unsigned i = 0; i < listeners.size(); i++) {
        // 2026-12-21 (iteration 284): forward is a Vec3 (include/unk_481390.h). Previous line (commit f1e7bcc): `Vec3
        // dir(*(Vec3*)&forward);`.
        Vec3 dir(forward);
        Normalize(dir);
        Car* oc = listeners[i]->car;
        CarBody* ownBody = ownCar->body;
        rel = oc->body->position - ownBody->position;
        rel.y = 0;
        ScenePoint diff = oc->body->position - ownBody->position;
        diff.y = 0;
        r3 = (oc->body->position + oc->body->vel) - (ownBody->position + ownBody->vel);
        r3.y = 0;
        CarBody* ocb = oc->body;
        v4 = (ocb->position + ocb->vel) - ownBody->position;
        v4.y = 0;
        // 2026-12-23 (iteration 320): one expression (the original stores r3's / v4's zero y before the last faddp; 191 -> 183,
        // x87check 0 differing). Previous lines: commit ec81b350.
        float along = diff.x * forward.x + diff.y * forward.y + diff.z * forward.z;
        Vec3 otherFwd;
        // 2026-12-19 (iteration 277): stored z, y, x (was x, y, z at commit f85f30c): the original's loads x, z, y and registers (197 -> 193)
        otherFwd.z = ocb->local.m[10];
        otherFwd.y = ocb->local.m[9];
        otherFwd.x = ocb->local.m[8];
#if 0 // 2026-12-19 (iteration 277): the speed tests are ForwardSpeed() calls (the helper above this function). Old text (commit f85f30c):
        float ownSpeed = 0;
        if (ownBody->vel.x * ownBody->vel.x + ownBody->vel.y * ownBody->vel.y + ownBody->vel.z * ownBody->vel.z > 0.0f) {
            ownSpeed = ownFwd.y * ownBody->vel.y;
            ownSpeed = ownFwd.z * ownBody->vel.z + ownSpeed;
            ownSpeed = ownFwd.x * ownBody->vel.x + ownSpeed;
        }
#endif
        float ownSpeed = ForwardSpeed(ownFwd, ownCar);
        unk568 = ownSpeed;
#if 0 // 2026-12-19 (iteration 277): ForwardSpeed() call. Old text (commit f85f30c):
        float otherSpeed = 0;
        if (ocb->vel.x * ocb->vel.x + ocb->vel.y * ocb->vel.y + ocb->vel.z * ocb->vel.z > 0.0f) {
            otherSpeed = otherFwd.y * ocb->vel.y;
            otherSpeed = otherFwd.z * ocb->vel.z + otherSpeed;
            otherSpeed = otherFwd.x * ocb->vel.x + otherSpeed;
        }
#endif
        float otherSpeed = ForwardSpeed(otherFwd, oc);
#if 0 // 2026-12-18 (iteration 269): the distance is the CSE of two rel.Length() calls (the line after the #endif). Old text:
        float distance;
        if (along > 0.0f && ((distance = rel.Length()) < 30.0f || (distance < 40.0f && unk164 == 1))) {
#endif
        if (along > 0.0f && (rel.Length() < 30.0f || (rel.Length() < 40.0f && unk164 == 1))) {
            if (ownSpeed > otherSpeed || unk164 == 1) {
                Obstacle* ob = &obstacles[i];
                unkbc = 1;
                ob->valid = 1;
                ob->unk0.x = ocb->position.x;
                ob->unk0.y = ocb->position.y;
                ob->unk0.z = ocb->position.z;
                ob->unk0.y = 0;
                ob->leftDone = 0;
                ob->rightDone = 0;
                ob->side = 0;
                BuildObstacleCorners(ob, ocb);
                ob->unk4c.x = ocb->local.m[8];
                ob->unk4c.z = ocb->local.m[10];
                ob->unk4c.y = ocb->local.m[9];
                ob->unk40.x = ocb->vel.x;
                ob->unk40.y = ocb->vel.y;
                ob->unk40.z = ocb->vel.z;
                obstacleCount++;
            } else {
                obstacles[i].valid = 0;
            }
        } else {
            obstacles[i].valid = 0;
        }
    }
}

// v *= k on all three components, including a zeroed y (the original's normalise-all-components form, NOTES.md
// iteration 105: VC6 then keeps the y terms of later dot products). The plain `v.y *= k` spellings (all 27 operand
// forms x 6 orders tried) swap the fld/fmul operand order of three products; reading y and z into locals first
// reproduces it. fakematch: those two locals.
static inline void ScaleVec(Vec3& v, float k)
{
    float y = v.y, z = v.z; // fakematch: operand order of the y/z products
    v.x = v.x * k;
    v.y = y * k;
    v.z = z * k;
}

// FUNCTION: RALLYTROPHY 0x4a0420
// `float f` is declared inside each do-loop body (variable scope, not reference counts, decides the slot swap).
// Function-scope RotMatrix (empty dtor, EH state 0) re-initialised by the out-of-line 0x4b5760; `up` is block-local.
// History: analysis/history/unk_49fee0.md
void AIDriver::FUN_004a0420()
{
    float best = 0.0f;
    float leftSum = 0.0f;
    float rightSum = 0.0f;
    RawMatrix rot;
    // 2026-12-15 (iteration 230): `MulPod tmp;` retired with MulPod.
    int found = 0;
    unsigned int i = 0;
    Vec3 dir;
    float dotV1, dotA1, dotV2, dotA2;
    int again;
    float best2;
    Car* car = player->car;

    // Unit vectors of the velocity (vel) and of the lateral axis (axis).
    Vec3 vel;
    vel.x = car->body->vel.x;
    vel.y = 0.0f;
    vel.z = car->body->vel.z;
    float len = (float)sqrt(vel.z * vel.z + vel.x * vel.x);
    ScaleVec(vel, 1.0f / len); // y is 0 but scaled with the rest: VC6 keeps the y terms of the dot products
    Vec3 axis(unkd4);
    float q = axis.x * axis.x;
    q = axis.z * axis.z + q;
    q = axis.y * axis.y + q;
    float len2 = (float)sqrt(q);
    ScaleVec(axis, 1.0f / len2);
    for (i = 0; i < listeners.size(); i++) {
        if (obstacles[i].valid) {
            Vec3 t(unkd4);
            t.y = 0.0f;
            float r = FUN_004a0e60(&obstacles[i], &t);
            if (r != -1.0f) {
                if (best < r) {
                    best = r;
                    scanIndex = i;
                }
                found = 1;
                obstacles[i].side = 1;
            }
        }
    }
    if (!found) {
        unk164 = 0;
        return;
    }

    for (i = 0; i < listeners.size(); i++) {
        if (obstacles[i].valid && obstacles[i].side != 1) {
            Vec3 p;
            Vec3 rs = obstacles[i].unk0 - car->body->position;
            p.z = -unkd4.x;
            p.x = unkd4.z;
            rs.y = 0.0f;
            p.y = 0.0f;
            float d = rs.z * p.z;
            d += rs.x * p.x;
            if (d < 0.0f) {
                obstacles[i].side = 2;
            } else {
                obstacles[i].side = 3;
            }
        }
    }

    dir.x = unkd4.x;
    dir.z = unkd4.z;
    dir.y = 0.0f;
    do {
        float f;
        again = 0;
        int idx = scanIndex;
        leftSum += FUN_004a1050(&obstacles[idx], &dir, 1);
        obstacles[scanIndex].leftDone = 1;
        if (leftSum == 0.0f) {
            dir.x = 0.0f;
            dir.y = 1.0f;
            dir.z = 0.0f;
        } else {
            {
                Vec3 up(0.0f, 1.0f, 0.0f);
                rot.FromAxisAngle(up, -leftSum);
            }
            dir = unkd4 * rot; // 0x4b5850
            dir.y = 0.0f;
        }
        best2 = 1000.0f;
        int calls = 0;
        for (i = 0; i < listeners.size(); i++) {
            Obstacle* o = &obstacles[i];
            f = -1.0f;
            if (o->valid && !o->leftDone && (o->side == 2 || o->side == 1)) {
                f = FUN_004a0e60(o, &dir);
                calls++;
            }
            if (f >= 0.0f) {
                again = 1;
            } else {
                // Sums as statements: inside one expression VC6 reorders the terms.
                float sq = dir.x * dir.x;
                sq += dir.z * dir.z;
                sq += dir.y * dir.y;
                float inv = 1.0f / (float)sqrt(sq);
                Vec3 n;
                n.x = inv * dir.x;
                n.y = inv * dir.y;
                float nz = inv * dir.z;
                dotV1 = n.x * vel.x;
                dotV1 += n.y * vel.y;
                dotV1 += nz * vel.z;
                dotA1 = n.x * axis.x;
                dotA1 += nz * axis.z;
                dotA1 += n.y * axis.y;
            }
            if (best2 <= f && !listeners[scanIndex]->local) {
                continue;
            }
            if (f == -1.0f) {
                continue;
            }
            if (!listeners[scanIndex]->local) {
                scanIndex = i;
                best2 = f;
            } else {
                best2 = 0.0f;
                scanIndex = i;
            }
        }
        if (!calls) again = 0;
        if (f > best) {
            best = f;
        }
    } while (again);

    dir.x = unkd4.x;
    dir.z = unkd4.z;
    dir.y = 0.0f;
    do {
        float f;
        again = 0;
        rightSum += FUN_004a1050(&obstacles[scanIndex], &dir, 0);
        obstacles[scanIndex].rightDone = 1;
        if (rightSum == 0.0f) {
            dir.x = 0.0f;
            dir.y = 1.0f;
            dir.z = 0.0f;
        } else {
            {
                Vec3 up(0.0f, 1.0f, 0.0f);
                rot.FromAxisAngle(up, rightSum);
            }
            dir = unkd4 * rot; // 0x4b5850
            dir.y = 0.0f;
        }
        best2 = 1000.0f;
        int calls = 0;
        for (i = 0; i < listeners.size(); i++) {
            Obstacle* o = &obstacles[i];
            f = -1.0f;
            if (o->valid && !o->rightDone && (o->side == 3 || o->side == 1)) {
                f = FUN_004a0e60(o, &dir);
                calls++;
            }
            if (f >= 0.0f) {
                again = 1;
            } else {
                // Sums as statements: inside one expression VC6 reorders the terms.
                float sq = dir.x * dir.x;
                sq += dir.z * dir.z;
                sq += dir.y * dir.y;
                float inv = 1.0f / (float)sqrt(sq);
                Vec3 n;
                n.x = inv * dir.x;
                n.y = inv * dir.y;
                float nz = inv * dir.z;
                dotV2 = n.x * vel.x;
                dotV2 += n.y * vel.y;
                dotV2 += nz * vel.z;
                dotA2 = n.x * axis.x;
                dotA2 += nz * axis.z;
                dotA2 += n.y * axis.y;
            }
            if (best2 <= f && !listeners[scanIndex]->local) {
                continue;
            }
            if (f == -1.0f) {
                continue;
            }
            if (!listeners[scanIndex]->local) {
                scanIndex = i;
                best2 = f;
            } else {
                best2 = 0.0f;
                scanIndex = i;
            }
        }
        if (!calls) again = 0;
        if (f > best) {
            best = f;
        }
    } while (again);

    unk564 = dotA2;
    unk56c = dotA1;
    double right = dotV2;
    right += dotA2;
    if (right < dotA1 + dotV1) {
        unk110 = dotA2;
        unk558 = 2;
        if (dotA2 < 0.0f && (!listeners[scanIndex]->local || car->body->vel.Length() < 5.0f)) {
            unk110 = 0.0f;
        }
    } else {
        unk110 = -dotA1;
        unk558 = 1;
        if (unk110 > 0.0f && (!listeners[scanIndex]->local || car->body->vel.Length() < 5.0f)) {
            unk110 = 0.0f;
        }
    }
    float limit = DAT_00500e98;
    if (DAT_0050132c == 0) {
        limit = DAT_00500e98 + 0.15f;
    } else if (DAT_0050132c == 1) {
        limit = DAT_00500e98 + 0.03f;
    }
    // 2026-12-18 (iteration 268): FUN_0049f1f0 -> CanOvertake in the two calls below (previous text: commit fcea41e).
    if (limit < unk110) {
        if (!CanOvertake(listeners[scanIndex])) {
            unk110 = 0.1f;
        } else if (!listeners[scanIndex]->local) {
            unk110 = 0.1f;
        }
    } else if (unk110 < -limit) {
        if (!CanOvertake(listeners[scanIndex]) || !listeners[scanIndex]->local) {
            unk110 = -0.1f;
        }
    }
    if (car->body->vel.Length() < 1.0f) {
        unk110 = 0.0f;
    }
}


// Scales the x/z components of a vector to unit length (inline in the original, 0x4a0e60).
static inline void NormalizeXZ(Vec3* v)
{
    float inv = 1.0f / (float)sqrt(v->z * v->z + v->x * v->x);
    v->x = inv * v->x;
    v->z = inv * v->z;
}

// FUNCTION: RALLYTROPHY 0x4a0e60
// The second parameter is unused (a Vec3* the caller passes). lat is normalised on all three components
// (`lat.x *= inv; lat.y *= inv; lat.z *= inv;`), including the zeroed y: VC6 only folds lat.y * inv to 0 later, so the
// y terms of the dot products below stay (NOTES.md iteration 105, zero-fold). A plain full-vector scale, no steering.
// 2026-12-15 (iteration 243): `own` is the real CarBody (vel.z / vel.x, position): still exact.
// History: analysis/history/unk_49fee0.md
float AIDriver::FUN_004a0e60(Obstacle* ob, Vec3* unused)
{
    // 2026-12-22 (iteration 288): box is Vec3 (Vec3Slot is the spline parameter block). Previous line (commit 616d4ef): `Vec3Slot box[4];`.
    Vec3 box[4];
    float hi = -100.0f;
    float lo = 100.0f;
    Car* car = player->car;
    CarBody* own;
    Vec3 lat;
    own = car->body;
    lat.x = own->vel.z;
    lat.y = 0;
    lat.z = -own->vel.x;
    float len = (float)sqrt(lat.z * lat.z + lat.x * lat.x);
    float inv = 1.0f / len;
    lat.x *= inv;
    lat.y *= inv;
    lat.z *= inv;
    for (int i = 0; i < 8; i++) {
        // 2026-12-21 (iteration 284): corners are Vec3 (include/unk_481390.h). Previous line (commit f1e7bcc): `Vec3 t =
        // *(Vec3*)&ob->corners[i] - own->position;`.
        Vec3 t = ob->corners[i] - own->position;
        float d = t.y * lat.y;
        d = t.z * lat.z + d;
        d = t.x * lat.x + d;
        if (d > hi) {
            hi = d;
        }
        if (d < lo) {
            lo = d;
        }
    }
    unk90 = 1.0f;
    if ((hi > 1.2f && lo > 1.2f) || (hi < -1.2f && lo < -1.2f)) {
        return -1.0f;
    }
    Vec3 d = ob->unk0 - own->position;
    d.y = 0;
    return (float)sqrt(d.x * d.x + d.z * d.z);
}

// Transforms *point in place by the 4x4 matrix (row vectors, translation in row 3); the same
// hand-written x87 block as the sound module's TRANSFORM_POINT, storing back into the point.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define TRANSFORM_IN_PLACE() \
    __asm mov ecx, point \
    __asm mov edx, matrix \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+16] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+20] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+24] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+32] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+36] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+40] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+48] \
    __asm fxch st(1) \
    __asm fadd dword ptr [edx+52] \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+56] \
    __asm fxch st(1) \
    __asm fstp dword ptr [ecx] \
    __asm fstp dword ptr [ecx+8] \
    __asm fstp dword ptr [ecx+4]


// FUNCTION: RALLYTROPHY 0x4a1050
// `int idx;` is UNINITIALISED here: VC6 gives it the `side` argument's slot, so no volatile read is needed.
// Matrix chains read through named per-branch locals; the position is re-read after the asm via a second `Car*
// posCar`.
// 2026-12-15 (iteration 243): the bodies are the real CarBody (boundsA.a / .b = the 0xa0 / 0xac box, local.m, position): still exact.
// History: analysis/history/unk_49fee0.md
float AIDriver::FUN_004a1050(Obstacle* ob, Vec3* dir, int side)
{
    // 2026-12-22 (iteration 288): box is Vec3 (Vec3Slot is the spline parameter block). Previous line (commit 616d4ef): `Vec3Slot box[4];`.
    Vec3 box[4];
    Car* car = player->car;
    CarBody* own = car->body;
    Vec3 c;
    if (side) {
        c.x = own->boundsA.b.x;
        c.z = own->boundsA.b.z;
        c.y = own->boundsA.a.y;
        Car* xformCar = player->car;
        CarBody* body = xformCar->body;
        const float* matrix = body->local.m;
        Vec3* point = &c;
        TRANSFORM_IN_PLACE();
        Car* posCar = player->car;
        Vec3* pos = &posCar->body->position;
        c.x = c.x + pos->x;
        c.y = c.y + pos->y;
        c.z = c.z + pos->z;
    } else {
        c.x = own->boundsA.a.x;
        c.z = own->boundsA.b.z;
        c.y = own->boundsA.a.y;
        Car* xformCar = player->car;
        CarBody* body = xformCar->body;
        const float* matrix = body->local.m;
        Vec3* point = &c;
        TRANSFORM_IN_PLACE();
        Car* posCar = player->car;
        Vec3* pos = &posCar->body->position;
        c.x = c.x + pos->x;
        c.y = c.y + pos->y;
        c.z = c.z + pos->z;
    }
    float best = side ? 1000.0f : -1000.0f;
    int idx; // original bug: never initialised; read if no corner beats `best` (VC6 loads it from the `side` argument slot)
    Vec3 perp;
    perp.x = forward.z;
    perp.y = 0;
    perp.z = -forward.x;
    for (int i = 0; i < 8; i++) {
        // 2026-12-21 (iteration 284): corners are Vec3 (include/unk_481390.h). Previous line (commit f1e7bcc): `Vec3 t =
        // *(Vec3*)&ob->corners[i] - car->body->position;`.
        Vec3 t = ob->corners[i] - car->body->position;
        float d = t.z * perp.z + t.x * perp.x;
        if (side) {
            if (d < best) {
                best = d;
                idx = i;
            }
        } else {
            if (d > best) {
                idx = i;
                best = d;
            }
        }
    }
    // 2026-12-21 (iteration 284): corners are Vec3 (include/unk_481390.h). Previous line (commit f1e7bcc): `Vec3 e =
    // *(Vec3*)&ob->corners[idx] - c;`.
    Vec3 e = ob->corners[idx] - c;
    float inv = 1.0f / (float)sqrt(e.x * e.x + e.z * e.z + e.y * e.y);
    e.x *= inv;
    e.y *= inv;
    e.z *= inv;
    Vec3 f;
    f.x = dir->x;
    f.y = dir->y;
    f.z = dir->z;
    double ls = sqrt(f.z * f.z + f.y * f.y + f.x * f.x);
    float inv2 = (float)(DAT_004e1348 / ls);
    float x = f.x, y = f.y, z = f.z;
    f.x = inv2 * x;
    f.y = inv2 * y;
    f.z = inv2 * z;
    float ez = e.z, ey = e.y;
    return (float)(1.0f - (ez * f.z + ey * f.y + e.x * f.x));
}

// original: FUN_004a1390
// In-place x87 transform of *point by the body matrix (TRANSFORM_IN_PLACE above); as an inline function its asm
// forces the ebp frame and memory homes of the original.
// 2026-12-21 (iteration 284): corners are Vec3 (include/unk_481390.h). Previous line (commit f1e7bcc): `inline void XformInPlace(Vec3Slot*
// point, const float* matrix)`.
inline void XformInPlace(Vec3* point, const float* matrix)
{
    TRANSFORM_IN_PLACE();
}

// FUNCTION: RALLYTROPHY 0x4a1390
// 2026-12-15 (iteration 243): takes the real CarBody (boundsA.a = min, boundsA.b = max, local.m, position; was the AiBody view): still exact.
// History: analysis/history/unk_49fee0.md
void AIDriver::BuildObstacleCorners(Obstacle* ob, CarBody* src)
{
    // The eight corners of the body's local bounding box, min/max picked per axis.
    int n = 0;
    for (int ix = 0; ix < 2; ix++)
        for (int iy = 0; iy < 2; iy++)
            for (int iz = 0; iz < 2; iz++) {
                if (!ix) ob->corners[n].x = src->boundsA.a.x; else ob->corners[n].x = src->boundsA.b.x;
                if (!iy) ob->corners[n].y = src->boundsA.a.y; else ob->corners[n].y = src->boundsA.b.y;
                if (!iz) ob->corners[n].z = src->boundsA.a.z; else ob->corners[n].z = src->boundsA.b.z;
                n++;
            }
    // Into world space: rotate by the body matrix (translation = row 3), then add the position.
    for (int i = 0; i < 8; i++) {
        // 2026-12-21 (iteration 284): corners are Vec3 (include/unk_481390.h). Previous line (commit f1e7bcc): `Vec3Slot* p =
        // &ob->corners[i];`.
        Vec3* p = &ob->corners[i];
        XformInPlace(p, src->local.m);
        Vec3* pos = &src->position;
        p->x += pos->x;
        p->y += pos->y;
        p->z += pos->z;
    }
}

// FUNCTION: RALLYTROPHY 0x4a14b0
// SYMBOL: _$E23
typedef void Generated_4a14b0();

// FUNCTION: RALLYTROPHY 0x4a14d0
// SYMBOL: _$E22
typedef void Generated_4a14d0();
