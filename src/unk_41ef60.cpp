// Car body contact response: turns the contact records into forces/torques on the body.
#include "unk_41ef60.h"
#include "scene_object.h"

struct PV { float x, y, z; };
struct PVm { float x, y, z; PV operator*(float k) const; };   // 0x40b0c0, POD result read through eax
Vec3 FUN_004203e0(const Vec3& a, const Vec3& b); // 0x4203e0 cross product
#include <math.h>
extern float DAT_004e1348;
extern float DAT_004e1448;
extern float DAT_004e134c;
extern float DAT_004e1444;
extern float DAT_004e1440;
extern float DAT_004e13dc;

#define NEG(f) (*(unsigned int*)&(f) & 0x80000000)
#define V(o) (*(Vec3*)((char*)this + (o)))
#define BF(o) (*(float*)((char*)this + (o)))
#define SF(o) (*(float*)((char*)stage + (o)))
// Stage per-surface tables indexed by the triangle's id.
#define SID(c) (*(short*)((c)->tri + 0x10))

inline int FB(float f) { return *(int*)&f; }

// Hand-written x87 blocks (inline assembler in the original).
inline void Xform(float* o, const float* p, const float* m)
{
    __asm {
        mov ecx, p
        mov edx, m
        mov eax, o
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
        fadd dword ptr [edx+0x30]
        fxch st(1)
        fadd dword ptr [edx+0x34]
        fxch st(2)
        fadd dword ptr [edx+0x38]
        fxch st(1)
        fstp dword ptr [eax]
        fstp dword ptr [eax+8]
        fstp dword ptr [eax+4]
    }
}

inline void CrossAsm(float* o, const float* a, const float* b)
{
    __asm {
        mov ecx, a
        mov edx, b
        mov eax, o
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx]
        fxch st(2)
        fsubp st(5), st
        fsubp st(3), st
        fsubp st(1), st
        fxch st(2)
        fstp dword ptr [eax]
        fstp dword ptr [eax+4]
        fstp dword ptr [eax+8]
    }
}

// Force at a point: accumulates force and torque (Vec3 members at +0x1e4 / +0x1f0).
static __forceinline void AddWorldForce(RespBody* b, const Vec3& f, const Vec3& pt)
{
    Vec3* fa = (Vec3*)((char*)b + 0x1e4);
    fa->x = f.x + fa->x;
    fa->y = f.y + fa->y;
    fa->z = f.z + fa->z;
    Vec3 arm(pt);
    arm -= *(Vec3*)((char*)b + 0x224);
    *(Vec3*)((char*)b + 0x1f0) += FUN_004203e0(f, arm);
}

// original: FUN_0041ef60
// NONMATCHING: RALLYTROPHY 0x41ef60
// Tried 2026-10-30 night: first loop rewritten with Vec3 v/c locals, direct PointVel pointer use, sign-branch order and negS compare flipped, 24 declaration-order permutations of posS/negS/limit/c (740->734 insns); loops 2-3 differ structurally (original has inlined Vec3 helper/normalize/operator* temps, 3319 vs our 3079 bytes), not reachable by local variants.
// Tried 2026-11-01 re-pass: re-derived every float sum association from the original x87 (pen, k denominator, dn, t2, p/q/F projections, work, first-loop d), fixed the depth test to read h[12..14] (n*d) not h[9..11]; e0..e2 now (a*s)*h[12] via a Vec3 copy; 740->712 insns, 3122 of 3319 bytes; still differs structurally (inlined Vec3 helper temps, per-axis select copies through int slots).
// 2026-11-16 round 29: no gain (589 insns, 3345/3319); tried loop counter spill/address-taken/volatile, h/c/limit decl orders, second-sqrt for inv (CSE'd back), n=h+8 bias pointer, arm/r/l as direct Vec3(h[i]-BF()) (arm: 3321 bytes, 113 hunks but 597 insns), none lowered insns.
// NONMATCHING: Xform (this+0x15c) and cross-product x87 blocks now inline asm like the original; frame matches; remaining diffs are register/stack allocation and statement order (3107 of 3319 bytes, 2990 differing).
// 2026-12-06 (rung 10, Sonnet): 3345 -> 3287 bytes (orig 3319), 2692 -> 2758 differing (byte count worse only because the code no longer happens to align; matching instruction lines 572 -> 684 of 933). Levers: cross product declared as returning Vec3 so `V(0x208) += FUN_004203e0(F, arm)` and the AddWorldForce helper (`-g` temp, force + torque) read the result through eax like the original; `if (depth * k > maxImpact)` / `(depth = -(..)) > limit` compare shapes; if/else on the sign instead of a ternary (keeps `fld a.x` before the branch); typed RespBody members (m[12], contacts, hitPos...) because operand order follows how a field is spelled; typed RespContact records, with the first loop using a walking pointer for the fields plus `contacts[i].active` (gives the original's two pointer induction variables and the loop counter in a stack slot). Still open: original zeroes through edx and keeps ebx = record pointer / edi = record + 0x20 (loop 2: 0x28, loop 3: 0x44; ours picks +0x18/+0x38/+0x48), so our prologue pushes ebx first; frame slot order of posS/negS/fp/fn is swapped.
// 2026-12-09 (rung 2, Sonnet, ~70 compiles): insdiff --norm 492 -> 366, 3287 -> 3298 bytes (orig 3319), 2758 -> 2729 differing. Levers: friction vector as ScenePoint (`vel -= n->operator*(dot)` reads the 0x40b0c0 result through eax), `tl` float used only for len and a separate `tg = tl * invDt` (tl stays an x87 value), `inv` from a second sqrt(t2), dir re-read as a Vec3 copy with fx/fy/fz all computed before the sign branches (fn arm first), cap tests written `fp.x > cap`. No gain: ct->active in loop 1 (3271 bytes, insdiff 359, 2946 differing: one induction pointer instead of the original's ebx/edi pair), double tl, declaration-order permutations of posS/negS/fp/fn/c/limit (no effect), explicit Vec3 add helper for the two cross-product accumulations (original: x = this + c at V(0x208), x = c + this in AddWorldForce), operand spelling of the q/m products. Open: zero kept in edx (ours ebx, so ebx is pushed at entry), the second sqrt is CSE'd back into tl, frame 0x10c vs 0x100.
// 2026-12-09 (iteration 118, rung 3b, ~70 compiles): no gain kept (best stays 3298 bytes, insdiff 366). Found: (a) `double t2d` accumulated z,y,x (`t2d = z*z; t2d += y*y; t2d += x*x`) + `if ((float)t2d > K)` + `float t2 = (float)t2d` + `double tl = sqrt(t2d)` + second `sqrt(t2)` stops the sqrt CSE and gives the original's `fst [vz]; fmul [vz]`, `fst [t2]; fcom K`, two fsqrt, tl on the x87 stack (needs `ct->len = (float)tl`; `ct->dir[2] = vel.z = inv * vel.z` gives the `fst`/`fstp` z pair); but every spelling that fixed that block moved later hunks and the total went 366 -> 378..435. (b) v.x as a `double vx` (original holds v.x on the x87 stack across the flag if/else, `fstp [ct->v[0]]` at the store) is the right shape for the flag arm (insdiff 428 with the (a) block, 464 alone). (c) Dead ends: single `float ff = ct->f` in loop 3 (386/392), `fp.x = fx + fp.x` / `+=` spellings (VC6 re-commutes: no change), union Vec3 member for dir, ct->active / `ct = &contacts[i]` per-iteration pointer in loop 1 (one induction pointer, 3275-3285 bytes), removing/adding reads in loop 3 (IV base stays dir[2]=0x48). Open: the IV bases (orig 0x20/0x28/0x44, ours 0x18/0x38/0x48) do not follow the first/last/only-read field of the loop in any of ~8 probes; fp/fn fz add keeps `fadd [mem]` (commuted) where the original has `fld fp.z; fadd st,st(1)`.
// 2026-12-13 (iteration 133, rung 3b, ~58 compiles): insdiff --norm 684 -> 655, 3298 -> 3295 bytes (orig 3319), 2729 -> 2721 differing. Kept (natural): `depth > limit` instead of `limit < depth` (-6 lines), and k's invInertia add as its own statement `k = k + invInertia;` (-23 lines). Probe results: (1) a local `RespContact* base = contacts` with `base[i].active` in loop 1 gives the original's ebx/edi pair (ebx = record, edi = record+const) but costs a spilled base slot and shifts zero to edi when declared late (v8: 830) or pushes ebx early when declared at the top (v9: 734; zero then lands in edx like the original); every placement was worse overall, saved in scratch/v9.cpp. (2) IV base offsets (orig 0x20/0x28/0x44, ours 0x18/0x38/0x48) did not move with dot/av statement order. (3) Original frame is 0xc larger: it has one more distinct Vec3 hidden-return temp (-0x118,-0x10c,-0x100,-0xf4 vs ours 3), so every temp after the first FUN_004204f0 call is 12 bytes off; scope moves of v/av/F/rn/bv to function scope did not add it. (4) No effect: operand commutation of imp/f/tg/bounce/dk/cap (canonicalised), `double` for depth/bounce/imp/k (worse), `(depth = -(..)) > limit`, chained vs separate zero stores, flipped compares of grip/maxImpact/t2/pen. Open: mass*K operand order in cap (orig fld mass; fmul K), fp/fn fz add (orig `fld fp.z; fadd st,st(1)`), the third/fourth hidden Vec3 temp.
// 2026-12-14 (iteration 149, rung 3b, ~32 compiles): 3295 -> 3319 bytes (size gap closed), 2721 -> 2696 differing, insdiff --norm 655 -> 655. Kept (natural): declaration order limit, c, posS, negS (the zero stores and Vec3 c copy now sit where the original has them in size). No gain: reusing r for the 0x208 cross (3232 bytes, 752 lines: the original recomputes arm), r built per component (759), arm without its brace scope (655, 3298), cap = K * mass / local K (canonicalised / 671), SurfaceGrip inline accessor for SF(0x42c..) at both or one site (665-674), float cf = ct->f in loop 3 (719; the original keeps f on the x87 stack across the m.* stores, ours reloads it), cf*(d*m) one-expression forms (660), double cf (683), posS/negS/limit other orders (656-659). Open: zero in edx (ours ebx pushed first), the fourth hidden Vec3 temp (orig -0x118, ours -0x10c), original's second fsqrt keeping tl on x87.
// 2026-12-14 (iteration 159, rung 3b, ~30 compiles): 3319 bytes kept, 2696 -> 2695 differing, insdiff --norm lines 341 -> 337. Kept (natural): q.y/q.z written as one-expression sums (fld m; fmul n order like the original), `Vec3 arm` built before `V(0x1fc) += F`. No gain: zero stores before limit/c (3295 bytes), ct->imp[] instead of av in the sign sums (369), explicit vel component subtract through a pointer (360), cap = mass; cap *= K (349), per-loop counters (361), i = 0 at top (353), arm copy after the first force add (353), base pointer for active (488, 3307), double w0 / sg temp / SF*w0 (354-365), fz inline (402). Open: zero in edx (ours ebx), original loads fld mass; fmul K, ct->f held on x87 in loop 3, IV bases.
void RespBody::Respond(void* car, void* stage, int flag)
{
    if (contactCount == 0) {
        return;
    }
    float limit;
    if (car != 0) {
        limit = *(float*)((char*)car + 0x1080);
    } else {
        limit = 1000.0f;
    }
    Vec3 c = *(Vec3*)((char*)this + 0x1cc);
    Vec3 posS;
    posS.x = posS.y = posS.z = 0.0f;
    Vec3 negS;
    negS.x = negS.y = negS.z = 0.0f;
    unsigned int i;
    RespContact* ct = contacts;
    for (i = 0; i < contactCount; i++, ct++) {
        Vec3 v;
        Vec3 av;
        if (flag != 0) {
            v = c;
            Vec3* w = &FUN_004204f0(*(Vec3*)ct->pt);
            v.x = c.x + w->x;
            float ty = c.y + w->y;
            *(int*)&v.y = *(int*)&ty;
            float tz = c.z + w->z;
            *(int*)&v.z = *(int*)&tz;
        } else {
            v.x = ct->v[0];
            *(int*)&v.y = *(int*)&ct->v[1];
            *(int*)&v.z = *(int*)&ct->v[2];
        }
        float d = v.x * ct->n[0]; d = v.y * ct->n[1] + d; d = v.z * ct->n[2] + d;
        if (NEG(d) == 0) {
            contacts[i].active = 0;
        } else {
            contacts[i].active = 1;
            av.x = ct->n[0] * d; av.y = ct->n[1] * d; av.z = ct->n[2] * d;
            ct->v[1] = v.y;
            ct->v[2] = v.z;
            ct->v[0] = v.x;
            ct->imp[0] = av.x;
            ct->imp[1] = av.y;
            ct->imp[2] = av.z;
            if (NEG(av.x) != 0) negS.x = negS.x + av.x; else posS.x = posS.x + av.x;
            if (NEG(av.y) != 0) negS.y = negS.y + av.y; else posS.y = posS.y + av.y;
            if (NEG(av.z) != 0) negS.z = negS.z + av.z; else posS.z = posS.z + av.z;
        }
    }
    if (*(int*)&posS.x < FB(0.001f)) posS.x = 0.001f;
    if (*(int*)&posS.y < FB(0.001f)) posS.y = 0.001f;
    if (*(int*)&posS.z < FB(0.001f)) posS.z = 0.001f;
    if (negS.x > DAT_004e1448) negS.x = -0.001f;
    if (negS.y > DAT_004e1448) negS.y = -0.001f;
    if (negS.z > DAT_004e1448) negS.z = -0.001f;
    negS.x = DAT_004e1348 / negS.x;
    negS.y = DAT_004e1348 / negS.y;
    negS.z = DAT_004e1348 / negS.z;
    posS.x = DAT_004e1348 / posS.x;
    posS.y = DAT_004e1348 / posS.y;
    posS.z = DAT_004e1348 / posS.z;
    float one = DAT_004e1348; float invDt = one / dt;

    Vec3 fp, fn;                    // accumulated impulse per axis (positive / negative parts)
    fp.x = fp.y = fp.z = 0.0f;
    fn.x = fn.y = fn.z = 0.0f;
    ct = contacts;
    for (i = 0; i < contactCount; i++, ct++) {
        if (ct->active != 0) {
            Vec3 a = *(Vec3*)ct->imp;
            float tx; if (NEG(a.x)) tx = a.x * negS.x; else tx = a.x * posS.x;
            float ty; if (NEG(a.y)) ty = a.y * negS.y; else ty = a.y * posS.y;
            float tz; if (NEG(a.z)) tz = a.z * negS.z; else tz = a.z * posS.z;
            a.x = tx * ct->imp[0];
            a.y = ty * ct->imp[1];
            a.z = tz * ct->imp[2];
            float pen = a.x * ct->n[0]; pen = a.z * ct->n[2] + pen; pen = -(a.y * ct->n[1] + pen);
            if (pen > DAT_004e134c) {
                Vec3 r = *(Vec3*)ct->pt;
                r -= *(Vec3*)((char*)this + 0x224);
                Vec3 rn;
                Vec3 bv;
                rn = FUN_004203e0(r, *(Vec3*)ct->n);
                Xform(&bv.x, &rn.x, (float*)((char*)this + 0x15c));
                CrossAsm(&rn.x, &bv.x, &r.x);
                float k = rn.x * ct->n[0]; k = rn.z * ct->n[2] + k; k = rn.y * ct->n[1] + k; k = k + invInertia;
                k = DAT_004e1348 / k;
                float imp = k * pen;

                // tangential (friction) direction: velocity minus its normal component
                ScenePoint vel(*(ScenePoint*)ct->v);
                vel -= ((ScenePoint*)ct->n)->operator*(ct->v[2] * ct->n[2] + ct->v[1] * ct->n[1] + ct->v[0] * ct->n[0]);
                float t2 = vel.z * vel.z + vel.y * vel.y + vel.x * vel.x;
                if (t2 > DAT_004e1444) {
                    float tl = (float)sqrt(t2);
                    float inv = DAT_004e1348 / (float)sqrt(t2);
                    vel.x = inv * vel.x;
                    ct->dir[0] = vel.x;
                    vel.y = vel.y * inv;
                    ct->dir[1] = vel.y;
                    vel.z = inv * vel.z;
                    ct->len = tl;
                    ct->dir[2] = vel.z;
                    float grip = SF(0x42c + SID(ct) * 4) * DAT_004e1440;
                    float tg = tl * invDt;
                    float f = imp * invDt;
                    if (tg < grip) {
                        f = (tg / grip) * f;
                    }
                    ct->f = f;
                    Vec3 dd = *(Vec3*)ct->dir;
                    float fx = dd.x * f, fy = dd.y * f, fz = f * dd.z;
                    if (NEG(dd.x) != 0) fn.x = fn.x - fx; else fp.x = fp.x + fx;
                    if (NEG(dd.y) != 0) fn.y = fn.y - fy; else fp.y = fp.y + fy;
                    if (NEG(dd.z) != 0) fn.z = fn.z - fz; else fp.z = fp.z + fz;
                } else {
                    ct->active = 0;
                }
                float bounce = SF(0x29c + SID(ct) * 4) * imp;
                Vec3 F = *(Vec3*)ct->n;
                F.x = F.x * bounce;
                F.y = F.y * bounce;
                F.z = F.z * bounce;
                {
                    Vec3 arm(*(Vec3*)ct->pt);
                    V(0x1fc) += F;
                    arm -= V(0x224);
                    V(0x208) += FUN_004203e0(F, arm);
                }
                if (car != 0) {
                    float depth = ct->imp[0] * ct->n[0]; depth = ct->imp[2] * ct->n[2] + depth; depth = -(ct->imp[1] * ct->n[1] + depth);
                    if (depth > limit) {
                        Vec3 l = *(Vec3*)ct->pt;
                        l -= *(Vec3*)((char*)this + 0x14);
                        Vec3 p;
                        p.x = l.z * m[2] + l.y * m[1] + l.x * m[0];
                        p.y = l.z * m[6] + l.y * m[5] + l.x * m[4];
                        p.z = l.z * m[10] + l.y * m[9] + l.x * m[8];
                        Vec3 q;
                        q.x = m[2] * ct->n[2]; q.x = m[1] * ct->n[1] + q.x; q.x = ct->n[0] * m[0] + q.x;
                        q.y = m[6] * ct->n[2] + m[5] * ct->n[1] + ct->n[0] * m[4];
                        q.z = m[10] * ct->n[2] + m[9] * ct->n[1] + ct->n[0] * m[8];
                        ((Car*)car)->AddContact(&p, &q, depth);
                        float dk = depth * k;
                        if (dk > maxImpact) {
                            hitNormal[0] = ct->n[0];
                            hitNormal[1] = ct->n[1];
                            hitNormal[2] = ct->n[2];
                            hitImpulse[0] = F.z * m[2] + F.y * m[1] + F.x * m[0];
                            hitImpulse[1] = F.z * m[6] + F.y * m[5] + F.x * m[4];
                            hitPos[2] = p.z;
                            hitPos[1] = p.y;
                            hitPos[0] = p.x;
                            hitImpulse[2] = F.z * m[10] + F.y * m[9] + F.x * m[8];
                            maxImpact = dk;
                        }
                    }
                }
            } else {
                ct->active = 0;
            }
        }
    }

    float cap = mass * DAT_004e1440;
    if (*(int*)&fp.x > *(int*)&cap) fp.x = cap / fp.x; else fp.x = 1.0f;
    if (*(int*)&fp.y > *(int*)&cap) fp.y = cap / fp.y; else fp.y = 1.0f;
    if (*(int*)&fp.z > *(int*)&cap) fp.z = cap / fp.z; else fp.z = 1.0f;
    if (*(int*)&fn.x > *(int*)&cap) fn.x = cap / fn.x; else fn.x = 1.0f;
    if (*(int*)&fn.y > *(int*)&cap) fn.y = cap / fn.y; else fn.y = 1.0f;
    if (*(int*)&fn.z > *(int*)&cap) fn.z = cap / fn.z; else fn.z = 1.0f;

    ct = contacts;
    for (i = 0; i < contactCount; i++, ct++) {
        if (ct->active != 0) {
            Vec3 unused3;
            Vec3 m;
            Vec3 d = *(Vec3*)ct->dir;
            *(int*)&m.x = NEG(d.x) != 0 ? *(int*)&fn.x : *(int*)&fp.x;
            *(int*)&m.y = NEG(d.y) != 0 ? *(int*)&fn.y : *(int*)&fp.y;
            float m2 = (NEG(d.z) != 0) ? fn.z : fp.z;
            m.x = d.x * m.x;
            m.y = d.y * m.y;
            m.x = ct->f * m.x;
            m.y = ct->f * m.y;
            m.z = ct->f * (m2 * d.z);
            float w0 = d.x * m.x; w0 = w0 + d.z * m.z; w0 = w0 + d.y * m.y; float work = w0 * SF(0x42c + SID(ct) * 4);
            if (*(int*)((char*)stage + 0x4cc + SID(ct) * 4) != 0 && ct->len > DAT_004e13dc && work > bestWork) {
                bestWork = work;
                workPos[0] = ct->pt[0];
                workPos[1] = ct->pt[1];
                workPos[2] = ct->pt[2];
                workNormal[0] = ct->n[0];
                workNormal[1] = ct->n[1];
                workNormal[2] = ct->n[2];
            }
            Vec3 g = *(Vec3*)ct->dir;
            g.x = g.x * work;
            g.y = g.y * work;
            g.z = g.z * work;
            AddWorldForce(this, -g, *(Vec3*)ct->pt);
        }
    }
    FUN_0041c010();
    contactCount = 0;
}
