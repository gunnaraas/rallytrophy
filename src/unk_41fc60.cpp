// 0x41fc60: resolve accumulated contacts of a car body into linear/angular impulses. Types: include/unk_41fc60.h.
#include "unk_41fc60.h"
#include "scene_object.h"

extern float DAT_004e134c, DAT_004e1348, DAT_004e1448;
Vec3 FUN_004203e0(const Vec3& a, const Vec3& b);   // cross product

#define F(p, o) (*(float*)((char*)(p) + (o)))
#define SP(p, o) (*(ScenePoint*)((char*)(p) + (o)))
#define V(p, o) (*(Vec3*)((char*)(p) + (o)))
#define BITS(x) (*(int*)&(x))
static inline void Scale(ScenePoint& v, float k) { v.x *= k; v.y *= k; v.z *= k; }
inline int Bits(const float& f) { return *(const int*)&f; }

// Plain (ctor-less) vector: copies are dword moves, like the original's by-value copies of contact vectors.
struct V3 { float x, y, z; };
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

// NONMATCHING: RALLYTROPHY 0x41fc60
// NONMATCHING: Xform (this+0x15c) and cross-product x87 blocks now inline asm like the original (shape matches); frame already matched; first loop/EH-state structure and slot allocation still differ (1719 of 1861 bytes, 1634 differing).
// Tried 2026-10-30 night: 17 variants (function-scope Vec3 for EH state 1, v write-back in loop 1, Vec3 copies of n/v/imp/pt, n passed as *(Vec3*)c->n, dot/decl/loop-form changes) only moved 393 to 387-402 insns; original keeps loop-1 accumulators on the FPU stack, copies n/v/imp/pt through Vec3 temps (EH states 5,7,0xa) and is 185 bytes larger, needs a whole-function Vec3-operator rewrite.
// Tried 2026-11-01 re-pass: fixed dot/pen/denominator/lp/ln/torque sums and the spd data (imp, not v) to the original's fadd order and fields, n passed as c->n; 10 more loop-1 v-copy/writeback variants (Vec3 copies, int-routed v1/v2, holder Vec3, volatile reads) stayed at 379-393 insns; still needs the whole-function Vec3 rewrite (built 1677 vs 1861 bytes).
// Tried 2026-11-13 pass: kept neg.y = neg.z = DAT and lp/ln as constructed Vec3(x,y,z) (397 -> 385 insns, 1732 -> 1727 bytes); r2/j as Vec3 copy of pt/n then scaled in place gives bigger size (1749-1755) but 408+ insns; rejected loop-count forms (i = cnt; i--), k<cnt loop 2, Vec3 copy of v, unsigned/int/float-compare tests on dot, k134c local (all 393-404 insns).
// Tried 2026-11-16 pass (r31): reorder.py hill climb on the pos/neg reciprocal stores (385 -> 382 insns, 1727 -> 1738 bytes); scalar px..nz accumulators, V3i (copy-ctor-less Vec3) copies of v/n in loop 1 stayed or got worse (385-421 insns).
// Tried 2026-12-06 (iteration 58, Sonnet, rung 10): 1737 -> 1796 bytes (original 1861), 284 -> 306 of 564 instructions aligned. Levers: Vec3 compound ops for the original's `fld x; fsub; int-copy y,z` shape (`Vec3 r(pt); r -= pos;`, `d -= pos14`, `*(Vec3*)(this+0x1fc) += j`, `+= FUN_004203e0(j, r2)` with no named temp); a plain V3 copy of c->v in loop 1 (v.x stays on the FPU stack, v.y/v.z go through dword temps; also moves the loop counter to a stack slot like the original); `if ((pen = -pen) > DAT)` / `if ((spd = -spd) > thresh)` for the original's `fchs; fst; fcomp`; lp/ln assigned per component. No 1.00 twin exists (v100.py finds none). Still open: the original holds the loop-2 contact pointer in a stack slot with edi = &c->imp, accumulates only three of the six sums on the FPU, and keeps the last d component on the FPU (`fsub; fst; fmul`).
// 2026-12-06 merge review: the agent's separate `float vx = c->v[0]` next to the V3 copy (306 of 564 original insns aligned) was NOT kept (a second read of the same field to steer x87 use); with vv.x the pass is 1790 bytes, 1605 differing, 299 of 564 aligned (from 284). The Vec3 field casts use the V(this, off) accessor next to F().
// 2026-12-09 (iteration 105, rung 2, ~90 compiles): 1790 -> 1846 bytes (original 1861), differing 1605 -> 1543, insdiff --norm 515 -> 296 lines. Levers: ScenePoint copy-ctor locals (vv, t, j: the x copy folds, y/z go through dword temps; t/j scaled in place per component), write-back of the unchanged c->v after the scale (the original stores v.x/y/z back; behaviour-neutral), neg.z then neg.y loaded from DAT separately (keeps both on the FPU), `neg.x > DAT` compare direction, reciprocals in x,y,z / neg,pos order, Bits(const float&) helper (the constant lands in a temp like the original), w products as `tx = w.x; if (sign) tx *= neg.x; else tx *= pos.x` (fld before the test), `c = base + i` in the for step (loop 1 then keeps the counter in memory like the original). Still open: original keeps cnt in edi and base in ebx (we swap them), neg.y/z/pos.y/z arms use `fxch; fadd mem; fxch` and `test [t.y],edx` (we hoist fld + faddp), thresh is an int copy in the original, r/r2 copy scheduling, `V += cross` operand order (original: result + this), loop-2 pointer setup (edi = c+0x34, ebx = c). No header edits needed except possibly ImpStage float member at 0x1080.
// 2026-12-09 (iteration 119, rung 3b, ~60 compiles): 1846 -> 1841 bytes (original 1861), differing 1543 -> 1563, insdiff --norm 296 -> 216 lines. Worked: reading the rotation rows (this+0x20) and position (this+0x14) through local float pointers m/p flips VC6's operand order for `local * member` to the original's `fld local; fmul member`, and `(d.z -= p[2]) * m[2]` gives the original's `fst`; sums accumulated z,y,x (`a = ..; a += ..`) for lp and the 0x250/0x254/0x258 stores; `spd * inv > F(this,0x240)` gives the original's `fcom mem; jne`. No effect or worse: base declared before cnt (321), k < cnt in loop 2 (302, 1834 bytes), c = base + k in loop 2 (1862 bytes but 331), separate dz copy, component-wise d (fsubr order), second pointer vp = c->v (292), re-reading base for loop 2 (232), BITS test/mask spellings, volatile reads of t, AccV `+=` operand order (VC6 canonicalises result+this to this+result), thresh as int pun and q pointer for 0x240 (-4 lines each, dropped as steering). Still open: cnt/base registers (edi/ebx swapped), the loop-1/loop-2 second induction pointers (orig edi = c+0x34 in loop 2, ours c+0x38), `fadd mem` accumulate arms (ours hoists fld t.y above the sign test), EH state 7 store position.
// Merge review 2026-12-09: kept with `d.z -= p[2]` as its own statement (natural; 219 lines, 1844 bytes, 1550 differing) instead of the
// in-expression `(d.z -= p[2]) * m[2]` (216 lines); the pointer locals and accumulated sums are kept as natural (no fakematch tag).
// 2026-12-13 (iteration 134, rung 3b, ~42 compiles): 1844 -> 1842 bytes (original 1861), differing 1550 -> 1544, insdiff --norm 402 -> 392 lines. Kept (natural): `F(this, 0x240) < spd * inv` and Bits(t.x/y/z) in the loop-1 sign tests. The -17 byte gap is 8 missing fxch: the original accumulates the y/z arms as `fxch st(k); fadd [t.y]; fxch st(k)` with `test [t.y],edx` (constant kept in edx), ours hoists one shared `fld t.y` above the sign test and uses faddp (VC6 head-merges the identical arm loads); operand order (t.y + neg.y), += form, int-array pun, const float* tp, volatile read of t.y in one arm, unsigned >> 31 and `< 0` tests all gave the same hoist or worse. No effect or worse: reversed 0x25c/0x260/0x264 store order (414), lp stores before the 0x258 sum, AddRev(d, s) with `s + d` (canonicalised to this + result, so the original's `fld [eax]; fadd this` for V += cross stays open), const ref to the cross result (reads a stack temp, 423), `k < cnt` in loop 2 (409), `c++`/byte-offset step in loop 1 (437), base re-read for loop 2 (443), Bits(dot) (402), Bits(w.x) in loop 2 (neutral). Still open: edi/ebx cnt/base swap, thresh as int copy (steering), `fld x; fsub; int-copy y,z` for r/r2, the loop-1 fxch accumulate arms.
// 2026-12-14 (iteration 147, rung 3b, ~42 compiles): no natural gain, source unchanged (1842 bytes, 1544 differing, 392 lines). Steps loop 2 as `c = base + k` gives 1858 bytes / 1509 differing but 459 lines (edi = c, original edi = c+0x34 with c kept in a stack slot), so not kept. No effect: ternary thresh (402), `for (i = 0, c = base; ...)`, c declared inside loop 1 (451), `ScenePoint& vr` for v (509), loop-1 bound read from this+0x23c (416), `n` pointer local in loop 2 (451), `ScenePoint r(pt.x - p.x, pt.y, pt.z)` (443), mixed `+=`/`x = x + t` accumulate arms and swapped spd/ln operands (canonicalised, identical), BITS() on t.y/t.z or t.x (402/392), lp stores moved between the 0x250/0x254/0x258 sums (identical; VC6 schedules them), `spd * inv > F(0x240)` (1844 bytes). Steered but not kept: `Vec3 tq = cross; V.x = tq.x + V.x ...` for the 0x208 add gives 1852 bytes / 1526 differing but 423 lines. Still open: cnt/base edi/ebx, loop-2 induction pointers, thresh int copy, loop-1 fxch arms, inv frame slot (orig ebp-0x20, ours -0x30).
// 2026-12-14 (iteration 153, rung 3b, ~42 compiles): 1842 bytes (original 1861), differing 1544 -> 1549, insdiff --norm 392 -> 377 lines. Kept (natural): file-local Scale(ScenePoint&, float) for the loop-1 impulse t (copy of n scaled in place; 392 -> 380 together with ip) and for j, and `const float* ip = c->imp` in loop 2 for the imp reads (387 alone; lever g). Steered, not kept: thresh as a one-float struct copy (F1) gives the original's int copy of st+0x1080 (hunk closes, but 380 -> 390 lines without Scale; 380 with it). No effect or worse: base[i]/base[k] indexing in either loop (441-451), Scale on c->imp in place with t re-read (1857 bytes but 518 lines), double accumulators for pos/neg (1926), sign-test spellings (u, +=, t + neg, aliases, z-first order), initialised dummy locals (no effect), n/v/ip+1 pointer locals in loops, np pointer in loop 2 (394-434), accumulated dot. Still open: cnt/base edi/ebx, loop-1 IV (orig eax = c+0x20), loop-1 fxch accumulate arms and `test mem,edx` with the constant held in edx, loop-2 edi = c+0x34.
void U40A850Body::FUN_0041fc60(void* stage, void* unused)
{
    unsigned cnt = *(unsigned*)((char*)this + 0x23c);
    if (cnt == 0) {
        return;
    }
    Vec3 pos, neg;
    ImpStage* st = (ImpStage*)stage;
    pos.x = pos.y = pos.z = 0.0f;
    neg.z = DAT_004e134c; neg.y = DAT_004e134c; neg.x = 0.0f;
    float thresh;
    if (st != 0) thresh = F(st, 0x1080); else thresh = 1000.0f;
    ImpContact* base = *(ImpContact**)((char*)this + 0x238);
    ImpContact* c = base;
    unsigned i;
    for (i = 0; i < cnt; i++, c = base + i) {
        ScenePoint vv(*(ScenePoint*)c->v);
        float dot = vv.y * c->n[1] + vv.z * c->n[2] + vv.x * c->n[0];
        if ((BITS(dot) & 0x80000000) == 0) {
            c->active = 0;
        } else {
            c->active = 1;
            ScenePoint t(*(ScenePoint*)c->n);
            Scale(t, dot);
            *(ScenePoint*)c->v = vv;
            *(ScenePoint*)c->imp = t;
            if (Bits(t.x) & 0x80000000) neg.x = neg.x + t.x; else pos.x = pos.x + t.x;
            if (Bits(t.y) & 0x80000000) neg.y = neg.y + t.y; else pos.y = pos.y + t.y;
            if (Bits(t.z) & 0x80000000) neg.z = neg.z + t.z; else pos.z = pos.z + t.z;
        }
    }
    if (BITS(pos.x) < Bits(0.001f)) pos.x = 0.001f;
    if (BITS(pos.y) < Bits(0.001f)) pos.y = 0.001f;
    if (BITS(pos.z) < Bits(0.001f)) pos.z = 0.001f;
    if (neg.x > DAT_004e1448) neg.x = -0.001f;
    if (neg.y > DAT_004e1448) neg.y = DAT_004e1448;
    if (neg.z > DAT_004e1448) neg.z = DAT_004e1448;
    neg.x = DAT_004e1348 / neg.x;
    neg.y = DAT_004e1348 / neg.y;
    neg.z = DAT_004e1348 / neg.z;
    pos.x = DAT_004e1348 / pos.x;
    pos.y = DAT_004e1348 / pos.y;
    pos.z = DAT_004e1348 / pos.z;

    c = base;
    for (unsigned k = 0; k < *(unsigned*)((char*)this + 0x23c); k++, c++) {
        if (c->active != 0) {
        const float* ip = c->imp;
        Vec3 w(*(Vec3*)c->imp);
        float tx = w.x; if ((BITS(w.x) & 0x80000000) != 0) tx *= neg.x; else tx *= pos.x;
        float ty = w.y; if ((BITS(w.y) & 0x80000000) != 0) ty *= neg.y; else ty *= pos.y;
        float tz = w.z; if ((BITS(w.z) & 0x80000000) != 0) tz *= neg.z; else tz *= pos.z;
        w.x = tx * ip[0]; w.y = ty * ip[1]; w.z = tz * ip[2];
        float pen = w.y * c->n[1]; pen = w.x * c->n[0] + pen; pen = w.z * c->n[2] + pen;
        if ((pen = -pen) > DAT_004e134c) {
        ScenePoint r(*(ScenePoint*)c->pt);
        Vec3 rn, av;
        r -= SP(this, 0x224);
        rn = FUN_004203e0(*(Vec3*)&r, *(Vec3*)c->n);
        Xform(&av.x, &rn.x, (float*)((char*)this + 0x15c));
        CrossAsm(&rn.x, &av.x, &r.x);
        float inv = DAT_004e1348 / (rn.y * c->n[1] + rn.z * c->n[2] + rn.x * c->n[0] + F(this, 0x130));
        float jj = inv * pen + inv * pen;
        ScenePoint j(*(ScenePoint*)c->n);
        Scale(j, jj);
        SP(this, 0x1fc) += j;
        {
            ScenePoint r2(*(ScenePoint*)c->pt);
            r2 -= SP(this, 0x224);
            V(this, 0x208) += FUN_004203e0(*(Vec3*)&j, *(Vec3*)&r2);
        }
        if (st != 0) {
            float spd = c->n[1] * ip[1]; spd = c->n[0] * ip[0] + spd; spd = c->n[2] * ip[2] + spd;
            if (thresh < (spd = -spd)) {
                Vec3 d(*(Vec3*)c->pt);
                // Rotation rows and position read through local pointers (the original multiplies `fld local; fmul member`); sums accumulated z, y, x.
                const float* m = &F(this, 0x20);
                const float* p = &F(this, 0x14);
                d.x -= p[0]; d.y -= p[1]; d.z -= p[2];
                Vec3 lp, ln;
                float a = d.z * m[2]; a += d.y * m[1]; a += d.x * m[0]; lp.x = a;
                float b = d.z * m[6]; b += d.y * m[5]; b += d.x * m[4]; lp.y = b;
                float e = d.z * m[10]; e += d.y * m[9]; e += d.x * m[8]; lp.z = e;
                ln.x = F(this, 0x24) * c->n[1] + F(this, 0x28) * c->n[2] + c->n[0] * F(this, 0x20);
                ln.y = c->n[0] * F(this, 0x30) + (F(this, 0x38) * c->n[2] + F(this, 0x34) * c->n[1]);
                ln.z = c->n[0] * F(this, 0x40) + (F(this, 0x48) * c->n[2] + F(this, 0x44) * c->n[1]);
                st->AddContact(&lp.x, &ln.x, spd);
                if (F(this, 0x240) < spd * inv) {
                    F(this, 0x25c) = c->n[0];
                    F(this, 0x260) = c->n[1];
                    F(this, 0x264) = c->n[2];
                    float s250 = j.z * m[2]; s250 += j.y * m[1]; s250 += j.x * m[0]; F(this, 0x250) = s250;
                    float s254 = j.z * m[6]; s254 += j.y * m[5]; s254 += j.x * m[4]; F(this, 0x254) = s254;
                    float s258 = j.z * m[10]; s258 += j.y * m[9]; s258 += j.x * m[8]; F(this, 0x258) = s258;
                    F(this, 0x24c) = lp.z;
                    F(this, 0x248) = lp.y;
                    F(this, 0x244) = lp.x;
                    F(this, 0x240) = spd * inv;
                }
            }
        }
        }
        }
    }
    FUN_0041c010();
    *(int*)((char*)this + 0x23c) = 0;
}
