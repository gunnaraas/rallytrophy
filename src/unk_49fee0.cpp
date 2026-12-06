// AI driver, part 2 (0x49fee0-0x4a14af): opponent scan and obstacle geometry.
// Obstacles are the other cars in front of this driver; see analysis/range-49b630.md section 4.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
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

// A rotation about an axis (0x4b5760); applied to a Vec3 by Vec3::operator* (0x4b5850).
struct RotMatrix {
    RotMatrix() {}
    void Set(const Vec3* axis, float angle); // 0x4b5760
    ~RotMatrix() {}
    float m[16];
};
// Result of the out-of-line 0x4b5850 Vec3 * RotMatrix (plain struct: no unwind state) and its thiscall view.
struct MulPod { float x, y, z; };
struct MulThis { MulPod* Mul(MulPod* out, const RotMatrix* m) const; };


// FUNCTION: RALLYTROPHY 0x49fee0
// Was: NONMATCHING (193 vs 189 bytes, 115 differing bytes; history below).
// 2026-12-06 (rung 10, ~55 compiles): EXACT. The flattened velocity is a copy-constructed Vec3 with y cleared
// afterwards (`Vec3 v(*(Vec3*)&body->vx); v.y = 0;`, the same shape as ownVel in 0x49ffa0) and the test is the
// inline `v.Length()` (VC6 drops the 0*0 term and keeps z in st0); `Car* car` / `AiBody* body` as two named locals and
// `unk110 = 0` before the copy give the original's eax chain and store order.
// Old history:
// 2026-12-03: 191 vs 189 bytes, 114 differing bytes. Original copies vx as a dword, keeps z in st0 (fst to v.z, z*z, then x*x from memory) and compares with fcomp m32 (no fcompp, no spare st regs); ours reloads z into extra FPU slots and ends in fld/fcompp. ~25 variants: Vec3 ctor/copy/field-wise, int copy of vx (193 B, 112 diff), z local, (float)sqrt, double len, DAT < len, swapped sum order.
// 2026-12-03 (later): ~20 more (z local + int vx copy, Flat() helper out-of-line call, double accumulator, field order): none under 114 diff; best stays (float)sqrt 191 B.
void AIDriver::FUN_0049fee0()
{
    unkb0 = unk110;
    Car* car = player->car;
    AiBody* body = (AiBody*)car->body;
    unk110 = 0;
    Vec3 v(*(Vec3*)&body->vx);
    v.y = 0;
    if (v.Length() > DAT_004e134c) {
        FUN_0049ffa0();
        if (unk554)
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
struct SubPod { float x, y, z; };
struct SubThis { SubPod* Sub(SubPod* out, const SubThis* o) const; }; // 0x414330, returns out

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

// NONMATCHING: RALLYTROPHY 0x49ffa0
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
void AIDriver::FUN_0049ffa0()
{
    AVec3 rel;
    AVec3 r3;
    AVec3 v4;
    Car* ownCar = player->car;
    AiBody* own = (AiBody*)ownCar->body;
    unk554 = 0;
    Vec3 ownVel(*(Vec3*)&own->vx);
    ownVel.y = 0;
    Vec3 ownFwd(own->Forward());
    unkbc = 0;
    for (unsigned i = 0; i < listeners.size(); i++) {
        Vec3 dir(*(Vec3*)&forward);
        Normalize(dir);
        Car* oc = listeners[i]->car;
        AiBody* ownBody = (AiBody*)ownCar->body;
        rel = ((AiBody*)oc->body)->position - ownBody->position;
        rel.y = 0;
        Vec3 diff = ((AiBody*)oc->body)->position - ownBody->position;
        diff.y = 0;
        r3 = (((AiBody*)oc->body)->position + *(Vec3*)&((AiBody*)oc->body)->vx) - (ownBody->position + *(Vec3*)&ownBody->vx);
        r3.y = 0;
        AiBody* ocb = (AiBody*)oc->body;
        v4 = (ocb->position + *(Vec3*)&ocb->vx) - ownBody->position;
        v4.y = 0;
        float along = diff.z * forward.z;
        along = diff.y * forward.y + along;
        along = diff.x * forward.x + along;
        Vec3 otherFwd(ocb->Forward());
        float ownSpeed = 0;
        if (ownBody->vx * ownBody->vx + ownBody->vy * ownBody->vy + ownBody->vz * ownBody->vz > 0.0f) {
            ownSpeed = ownFwd.y * ownBody->vy;
            ownSpeed = ownFwd.z * ownBody->vz + ownSpeed;
            ownSpeed = ownFwd.x * ownBody->vx + ownSpeed;
        }
        unk568 = ownSpeed;
        float otherSpeed = 0;
        if (ocb->vx * ocb->vx + ocb->vy * ocb->vy + ocb->vz * ocb->vz > 0.0f) {
            otherSpeed = otherFwd.y * ocb->vy;
            otherSpeed = otherFwd.z * ocb->vz + otherSpeed;
            otherSpeed = otherFwd.x * ocb->vx + otherSpeed;
        }
        Obstacle* ob = &obstacles[i];
        float distance;
        if (along > 0.0f && ((distance = rel.Length()) < 30.0f || (distance < 40.0f && unk164 == 1))) {
            if (ownSpeed > otherSpeed || unk164 == 1) {
                unkbc = 1;
                ob->valid = 1;
                ob->unk0.x = ocb->position.x;
                ob->unk0.y = ocb->position.y;
                ob->unk0.z = ocb->position.z;
                ob->unk0.y = 0;
                ob->leftDone = 0;
                ob->rightDone = 0;
                ob->side = 0;
                FUN_004a1390(ob, ocb);
                ob->unk4c.x = ocb->Forward().x;
                ob->unk4c.z = ocb->Forward().z;
                ob->unk4c.y = ocb->Forward().y;
                ob->unk40.x = ocb->vx;
                ob->unk40.y = ocb->vy;
                ob->unk40.z = ocb->vz;
                unk554++;
            } else {
                ob->valid = 0;
            }
        } else {
            ob->valid = 0;
        }
    }
}

// v *= k, one component at a time.
static inline void ScaleVec(Vec3& v, float k)
{
    v.x = v.x * k;
    { float c = v.y; v.y = c * k; }
    { float c = v.z; v.z = c * k; }
}

// FUNCTION: RALLYTROPHY 0x4a0420
// Was: NONMATCHING (2615/2615, 14 differing bytes: the slots of `best` and k/dotA1 swapped; history below).
// 2026-11-04 (ws-I): EH states and frame (0xb0) now exact. The missing 4th persistent object is a function-scope RotMatrix (empty dtor, state 0) re-initialised by the out-of-line 0x4b5760 (rot.Set(&up,..)); `up` is a block-local Vec3 destroyed before the multiply; Vec3*Rot (0x4b5850) and Sub return plain structs read through eax; p is a Vec3 declared before the Sub call. Left: scheduling/register differences.
// 2026-11-16 (r29): 208 -> 123 insns differ, 2583 -> 2615 bytes (size exact), 2156 -> 188 differing bytes: best/leftSum/rightSum declared before `rot` (immediate zero stores), separate len2/k2 for axis, `Vec3 up(0,1,0)`, `Vec3 t(*(Vec3*)&unkd4); t.y = 0` and p/dir stores x,z then y, `if (!calls) again = 0` (no `more` temp), first limit branch split into `if (!f) .. else if (!local)`. Left: p lea ecx hoist / register picks in the p loop, `found` mov ebx,1 ordering, dotV term fld order.
// 2026-11-16 (r30): reorder.py statement order (rightSum decl first, unk104/best, p.x, dir.x/z/y stores): 129 -> 124 insns differ (188 -> 192 bytes, size exact); found/best store order, early lea hoist (Vec3* alias, const ref, found placement) not movable by source.
// Current: 2546/2615 bytes, 2189 differing bytes, instruction-multiset delta 54. The target frame is 0xb0 vs 0xa4.
// Its unwind map arms separate cleanups for the argument/result Vec3 temporaries and the two branch-local rotation
// axes. Branch-local Vec3 `up` gives candidate states 4/5/6/7; the exact frame/register schedule still differs.
// Reading normalized vector fields directly reduced instruction-multiset delta 69->65 before the lifetime probes.
// Tried 2026-10-31: ~30 variants; 288->250 insns differ by building vel field-wise as a Vec3 (not Vec3Slot copy); p-before-rel, Vec3Slot/ctor forms of dir/vel/axis, sqrt term order did not help; original has baseline EH state 3 (ours 2) and frame 0xb0 (ours 0xa4), i.e. one more function-scope Vec3 object we cannot identify.
// Tried 2026-11-01 re-pass: 14 more variants (unused/dead-store/volatile/copy-init extra function-scope Vec3 at 6 positions, branchy `more` forms); best 250->243 insns (extra Vec3 pre with dead stores) but bytes grow and frame/EH states still differ; unreferenced Vec3 gets elided, and the 12-byte slot is still unidentified.
// 2026-11-18 (lever8): first loop's dir init as x,z,y: 192 -> 187 differing bytes (size exact; raw 260 -> 276). Volatile vel.y: `*(int*)&vel.y = found` removes it at exact size but 313 bytes (zero register: ebx replaces ebp for the EH state store, i=0 sinks); pointer/inline-member/NormalizeXZ/Dot3 forms all fold ny*0. Dead: found/best store order (6 forms), operand swaps of k/k2, double k, extra car/rightSum decl moves.
// 2026-11-18 (lever12): normalise products vel.z*k, axis.y*k2, axis.z*k2 as `{ float c = comp; comp = c * k; }` (plain-copy of the component) gives original's fld [comp]/fmul [k]: 187 -> 184 bytes, size exact. dotV1 plain-copy subsets (32) x term orders xyz/chain/zyx/yzx/xzy/yxz/zxy (224 compiles) and sqrt-sum term orders: no change at all (hunk 6 and the left-sum slot 0x20/0x1c unmoved).
// 2026-11-20: second loop reads obstacles[i] directly (no Obstacle* local): 184 -> 173 bytes, size exact.
// 2026-12-05 (rung 10, ~330 compiles): 173 -> 14 differing bytes, size exact, every instruction now equal; the volatile vel.y read is gone. Levers, all plain code: (1) `vel.y *= k` after `vel.y = 0.0f` (a full 3-component scale of the flattened velocity): VC6 folds the multiply away but then keeps the `ny * vel.y` terms, so no volatile/int pun is needed; (2) dot products, the sqrt sum and the side test as statement sums (`d = a; d += b;`), a `double right` for the final left-hand sum; (3) frame: `SubPod rs` declared inside the side loop (shares the 12-byte slot with `up`), the normalised direction as a `Vec3 n` (x, y) plus `float nz` (shares the t/p slot): frame layout now equal except one swap; (4) register rotation: direct Sub call instead of the SubP wrapper (this, argument, result evaluated in the original's order), `int idx = unk104` before the left FUN_004a1050 call; (5) first loop indexed (`obstacles[i].`, no walking `o`): unk104/best/found stores in the original order. Left: the slots of `best` (0x2c) and k/dotA1 (0x28) are swapped (14 offset bytes). Not movable: declaration order of any local (40 random orders, k/dots/f first), best/unk104 statement order, ternary/uninitialised-then-assigned best, vel.y scale position, len reuse; one variable for k and dotA1, k reused for k2, fewer best references all change the layout elsewhere. tools/slotmap.py's listing (build/slotmap/*.asm offsets) was the guide for (3).
// 2026-12-05 (rung 10, last mile, ~230 compiles incl. a 120-variant reorder.py run that found nothing): EXACT. The slot swap was variable SCOPE, not reference counts: `float f` is declared inside each do-loop body (two loop-local variables, 2 slot references each, sharing one slot) and `best2` is ONE function-scope variable (found by enumerating 32 scope partitions of f/best2/again/tmp/an uninitialised max; f alone fixed best vs k/dotA1 but swapped rightSum/car, f + best2 fixed both). Also plain-code cleanups at equal bytes: the `goto select` pair is an if/else (`if (f >= 0.0f) again = 1; else { dots }`, VC6 threads the f = -1 path itself); the velocity/axis scaling goes through the inline ScaleVec helper, which replaces the `vel.y *= k` fakematch and the plain-copy blocks (`v.y = v.y * k` / `*=` bodies give 6 bytes). Dead ends for the swap: unreferenced/dead/folded extra references to best, k or dotA1 (12 forms: none counts), block scope or inline-parameter k, an uninitialised `maxF` for the do-loops (VC6 puts it in best's slot, 35 bytes), again per loop (20), block-local tmp (no effect). Standalone toy (scratch): VC6 slot counts are flat per variable (no loop weighting); equal counts -> the variable whose LAST reference comes first gets the lower address; a low-count variable joins the most recently created compatible slot.
void AIDriver::FUN_004a0420()
{
    float best = 0.0f;
    float leftSum = 0.0f;
    float rightSum = 0.0f;
    RotMatrix rot;
    MulPod tmp;
    int found = 0;
    unsigned int i = 0;
    Vec3 dir;
    float dotV1, dotA1, dotV2, dotA2;
    int again;
    float best2;
    Car* car = player->car;

    // Unit vectors of the velocity (vel) and of the lateral axis (axis).
    Vec3 vel;
    vel.x = car->body->velocity[0];
    vel.y = 0.0f;
    vel.z = car->body->velocity[2];
    float len = (float)sqrt(vel.z * vel.z + vel.x * vel.x);
    ScaleVec(vel, 1.0f / len); // fakematch: y is 0, but after the (folded) scale VC6 keeps the y terms of the dot products
    Vec3 axis(*(Vec3*)&unkd4);
    float q = axis.x * axis.x;
    q = axis.z * axis.z + q;
    q = axis.y * axis.y + q;
    float len2 = (float)sqrt(q);
    ScaleVec(axis, 1.0f / len2);
    for (i = 0; i < listeners.size(); i++) {
        if (obstacles[i].valid) {
            Vec3 t(*(Vec3*)&unkd4);
            t.y = 0.0f;
            float r = FUN_004a0e60(&obstacles[i], &t);
            if (r != -1.0f) {
                if (best < r) {
                    best = r;
                    unk104 = i;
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
            SubPod rs; // loop-local: shares its frame slot with the `up` axes below
            ((const SubThis*)&obstacles[i].unk0)->Sub(&rs, (const SubThis*)&((CarBodyV*)car->body)->position);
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
        int idx = unk104;
        leftSum += FUN_004a1050(&obstacles[idx], (Vec3*)&dir, 1);
        obstacles[unk104].leftDone = 1;
        if (leftSum == 0.0f) {
            dir.x = 0.0f;
            dir.y = 1.0f;
            dir.z = 0.0f;
        } else {
            {
                Vec3 up(0.0f, 1.0f, 0.0f);
                rot.Set(&up, -leftSum);
            }
            MulPod* r = ((const MulThis*)&unkd4)->Mul(&tmp, &rot);
            dir.x = r->x; dir.y = r->y; dir.z = r->z;
            dir.y = 0.0f;
        }
        best2 = 1000.0f;
        int calls = 0;
        for (i = 0; i < listeners.size(); i++) {
            Obstacle* o = &obstacles[i];
            f = -1.0f;
            if (o->valid && !o->leftDone && (o->side == 2 || o->side == 1)) {
                f = FUN_004a0e60(o, (Vec3*)&dir);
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
            if (best2 <= f && !listeners[unk104]->local) {
                continue;
            }
            if (f == -1.0f) {
                continue;
            }
            if (!listeners[unk104]->local) {
                unk104 = i;
                best2 = f;
            } else {
                best2 = 0.0f;
                unk104 = i;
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
        rightSum += FUN_004a1050(&obstacles[unk104], (Vec3*)&dir, 0);
        obstacles[unk104].rightDone = 1;
        if (rightSum == 0.0f) {
            dir.x = 0.0f;
            dir.y = 1.0f;
            dir.z = 0.0f;
        } else {
            {
                Vec3 up(0.0f, 1.0f, 0.0f);
                rot.Set(&up, rightSum);
            }
            MulPod* r = ((const MulThis*)&unkd4)->Mul(&tmp, &rot);
            dir.x = r->x; dir.y = r->y; dir.z = r->z;
            dir.y = 0.0f;
        }
        best2 = 1000.0f;
        int calls = 0;
        for (i = 0; i < listeners.size(); i++) {
            Obstacle* o = &obstacles[i];
            f = -1.0f;
            if (o->valid && !o->rightDone && (o->side == 3 || o->side == 1)) {
                f = FUN_004a0e60(o, (Vec3*)&dir);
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
            if (best2 <= f && !listeners[unk104]->local) {
                continue;
            }
            if (f == -1.0f) {
                continue;
            }
            if (!listeners[unk104]->local) {
                unk104 = i;
                best2 = f;
            } else {
                best2 = 0.0f;
                unk104 = i;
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
        if (dotA2 < 0.0f && (!listeners[unk104]->local || ((Vec3*)car->body->velocity)->Length() < 5.0f)) {
            unk110 = 0.0f;
        }
    } else {
        unk110 = -dotA1;
        unk558 = 1;
        if (unk110 > 0.0f && (!listeners[unk104]->local || ((Vec3*)car->body->velocity)->Length() < 5.0f)) {
            unk110 = 0.0f;
        }
    }
    float limit = DAT_00500e98;
    if (DAT_0050132c == 0) {
        limit = DAT_00500e98 + 0.15f;
    } else if (DAT_0050132c == 1) {
        limit = DAT_00500e98 + 0.03f;
    }
    if (limit < unk110) {
        if (!FUN_0049f1f0(listeners[unk104])) {
            unk110 = 0.1f;
        } else if (!listeners[unk104]->local) {
            unk110 = 0.1f;
        }
    } else if (unk110 < -limit) {
        if (!FUN_0049f1f0(listeners[unk104]) || !listeners[unk104]->local) {
            unk110 = -0.1f;
        }
    }
    if (((Vec3*)car->body->velocity)->Length() < 1.0f) {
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
// The second parameter is unused (a Vec3* the caller passes).
// 2026-12-05 (rung 10): the volatile read of lat.y (and the `pl` alias) replaced by scaling all three components
// (`lat.y = inv * lat.y` after `lat.y = 0`): VC6 folds the product but keeps the y term of each dot product. Still exact.
float AIDriver::FUN_004a0e60(Obstacle* ob, Vec3* unused)
{
    Vec3Slot box[4];
    float hi = -100.0f;
    float lo = 100.0f;
    Car* car = player->car;
    AiBody* own;
    Vec3 lat;
    own = (AiBody*)car->body;
    lat.x = own->vz;
    lat.y = 0;
    lat.z = -own->vx;
    float len = (float)sqrt(lat.z * lat.z + lat.x * lat.x);
    float inv = 1.0f / len;
    lat.x = inv * lat.x;
    lat.y = inv * lat.y; // fakematch: folded away (y is 0), but after it VC6 keeps the y term of each dot product
    lat.z = inv * lat.z;
    for (int i = 0; i < 8; i++) {
        Vec3 t = *(Vec3*)&ob->corners[i] - own->position;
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
    Vec3 d = *(Vec3*)&ob->unk0 - own->position;
    d.y = 0;
    return (float)sqrt(d.x * d.x + d.z * d.z);
}

// Transforms *point in place by the 4x4 matrix (row vectors, translation in row 3); the same
// hand-written x87 block as the sound module's TRANSFORM_POINT, storing back into the point.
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
// Was: NONMATCHING (819/819, 25 differing bytes: `mov ebx,[ebp+0x10]` one slot early, from a volatile read of `side`; history below).
// 2026-12-05 (rung 10, last mile, 2 compiles): EXACT. `idx` is an UNINITIALISED local in the original (`int idx;`): VC6 gives it the `side` argument's slot as its home and loads ebx from there before the loop, which looked like `idx = side`. No volatile needed (same pattern as get_sockaddr's savehent).
// 2026-11-18 lever8 (~25 compiles, no gain, stays 49 bytes): volatile removed -> 816 bytes/299 diff, ebx=side is hoisted to the top `test` (CSE of the two side reads) with idx declared at top/before branches/after perp/in loop head/`idx = side` per branch/address-taken side/`side != 0`; idx=side in both branches 818/356, idx=const 817/686. Dropping car/own locals for per-use player->car->body in loop or box reads 827-851 bytes (worse).
// 2026-11-18 lever7 (~25 compiles, no gain, stays 24 norm/26 raw): double temp on c.z add, on perp.x/perp.z, on the return expression (34-38 worse); idx read after/between perp stores (26-36 worse: perp/EH stores hoist before ebx); point declared after matrix / assigned after / (Vec3*)&c.x / BodyMatrix inline helper / matrix hoisted above c.y (78 worse): lea still emitted before the matrix home store.
// 2026-11-15 reg sweep (~25 compiles): side branch matrix before point 18 -> 17 insns (49 bytes unchanged); else-branch swap, hoists, own/car chains, c.* load order all worse; matrix/point temps still edx/eax vs original ecx/ecx.
// 2026-11-13 pass: (float) cast on the return expression 14 -> 13 insns (return fld still one slot early elsewhere). No effect: matrix/point decl order, per-branch slot order (side: point first), const/DWORD/void* types, pos/matrix per-use or via car/own (worse), idx placement before/after/in perp or loop head (ebx hoist moves perp stores), named result.
// Logic complete (819 bytes, 70 -> 18 insns differ). Tried 2026-10-31 re-pass: f scale via `double ls = sqrt(..); float inv2 = (float)(DAT_004e1348 / ls);` (fld dword K; fdiv st,st(1)), ez/ey temps with e.x read directly, idx read after perp. Fixed: `best` assigned after the z add in the side branch
// (keeps the two y/z add tails from merging), volatile read of `side` for idx (no ebx hoist), e/f sums in original
// order. Tried 2026-10-31: inline-function and macro forms of the transform, operand swaps, volatile on matrix/point,
// many tails for f; Still differs: matrix/position pointer chain regs (ecx vs edx/eax), ebx=side load one slot early, return fld [ebp+0x10] one slot early; older note: the
// perp.z / EH-state store scheduling before the loop, and f's 1/len kept in memory (fdiv st,st(1)).
// 2026-12-04 (rung 10, ~300 compiles): 49 -> 25 bytes. The matrix chain reads through named locals per branch
// (`Car* xformCar = player->car; AiBody* body = ...; matrix = body->matrix;`, matrix before point) and the position
// re-read after the asm through a second `Car* posCar = player->car;`: all three chains now use the original's ecx
// / edx,eax,eax registers and the post-join allocation matches (body/cc only in one branch, or a function-scope cc,
// shifted every later register by one). `best` is a ternary after the corner block: VC6 threads it into both
// branches (same bytes as per-branch stores). Left: only `mov ebx,[ebp+0x10]` (idx = side) one slot early, from the
// volatile read; a plain `int idx = side` is merged with the top test load (816 B) under every form tried:
// unsigned/long/short/char idx, (int&)/*(DWORD*)/*&side, const int& alias, copy `int s = side` for the test or idx,
// idx per branch / in the loop init / at the top, `side != 0` / `(bool)` / `!!` tests, volatile param (worse),
// the corner block as an inline helper returning best (worse).
float AIDriver::FUN_004a1050(Obstacle* ob, Vec3* dir, int side)
{
    Vec3Slot box[4];
    Car* car = player->car;
    AiBody* own = (AiBody*)car->body;
    Vec3 c;
    if (side) {
        c.x = own->boxMax[0];
        c.z = own->boxMax[2];
        c.y = own->boxMin[1];
        Car* xformCar = player->car;
        AiBody* body = (AiBody*)xformCar->body;
        const float* matrix = body->matrix;
        Vec3* point = &c;
        TRANSFORM_IN_PLACE();
        Car* posCar = player->car;
        Vec3* pos = &((AiBody*)posCar->body)->position;
        c.x = c.x + pos->x;
        c.y = c.y + pos->y;
        c.z = c.z + pos->z;
    } else {
        c.x = own->boxMin[0];
        c.z = own->boxMax[2];
        c.y = own->boxMin[1];
        Car* xformCar = player->car;
        AiBody* body = (AiBody*)xformCar->body;
        const float* matrix = body->matrix;
        Vec3* point = &c;
        TRANSFORM_IN_PLACE();
        Car* posCar = player->car;
        Vec3* pos = &((AiBody*)posCar->body)->position;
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
        Vec3 t = *(Vec3*)&ob->corners[i] - ((AiBody*)car->body)->position;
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
    Vec3 e = *(Vec3*)&ob->corners[idx] - c;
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
inline void XformInPlace(Vec3Slot* point, const float* matrix)
{
    TRANSFORM_IN_PLACE();
}

// FUNCTION: RALLYTROPHY 0x4a1390
// Was: NONMATCHING (286/286, 54 differing bytes; history below).
// 2026-12-03: 287 vs 286 bytes, 198 differing bytes (was 251 B / 266 before the changes below). Frame, ix slot, src in esi, dword copies via ternary on Pod ints and the in-place x87 helper (as an inline function it gives the ebp frame) match; the transform loop keeps its induction pointer in a slot. Left: corner-loop register picks (original n=edx, iy=edi, iz=ecx; ours n=edi, iy=ebx, iz=edx) and the transform-loop pointer/counter homes. No effect: declaration order of ix/iy/iz/n (4 variants), row-level c++ pointer, operand order of the position adds, pointer-compare loop (worse).
// 2026-12-03 (rung 2, size gap): transform loop as for (k = 8; k; k--) with Vec3Slot* p = &ob->corners[8 - k] and p->x/y/z += position gives 286 B (size exact), 54 differing bytes (the plain i<8 index loop gives 58; the counted p++ loop was 287 B). No effect: do-while/--left, k-- with p++, operand-order adds, i down, pointer compare (297 B), copied position (300 B), bare corners[i] (284 B); corner loop n in for-init / n++ in index / computed index (57, 302, 292 B). tools/permute.py, 168 rounds (~2400 variants), no improvement on 54 B.
// 2026-12-03 (later): also no effect: ix/iy/iz declared up front, running Pod* c++, n++ in the for header, n declared in for-init, swapped ternary arms, != loop tests (285 B, 209 diff), hoisted min/max Pod pointers.
void AIDriver::FUN_004a1390(Obstacle* ob, AiBody* src)
{
    // The eight corners of the body's local bounding box, min/max picked per axis.
    int n = 0;
    for (int ix = 0; ix < 2; ix++)
        for (int iy = 0; iy < 2; iy++)
            for (int iz = 0; iz < 2; iz++) {
                if (!ix) ob->corners[n].x = src->boxMin[0]; else ob->corners[n].x = src->boxMax[0];
                if (!iy) ob->corners[n].y = src->boxMin[1]; else ob->corners[n].y = src->boxMax[1];
                if (!iz) ob->corners[n].z = src->boxMin[2]; else ob->corners[n].z = src->boxMax[2];
                n++;
            }
    // Into world space: rotate by the body matrix (translation = row 3), then add the position.
    for (int i = 0; i < 8; i++) {
        Vec3Slot* p = &ob->corners[i];
        XformInPlace(p, src->matrix);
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
