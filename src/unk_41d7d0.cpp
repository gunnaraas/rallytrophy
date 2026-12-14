// 0x41d7d0: body-vs-body collision (triangle model against triangle model). Types: include/unk_41d7d0.h.
#include "unk_41d7d0.h"
#include "unk_402d70.h"
#include "unk_419f00.h"
#include "scene_object.h"

extern float DAT_004e1348;
extern HashMap DAT_00508510;
extern unsigned int __cdecl FUN_0041ba60(const float* planes, const float* p);   // plane outcode

struct BodyTail {                      // contact bookkeeping at the end of a body
    char u0[0x234];
    ColModel** model;                  // 0x234
    CContact* contacts;                // 0x238
    int cnt;                           // 0x23c
};
#define B1(p) ((BodyTail*)(p))
#define FL(p, o) (*(float*)((char*)(p) + (o)))

// Scales a vector in place.
static inline void Scale(Vec3& v, float k)
{
    v.x *= k;
    v.y *= k;
    v.z *= k;
}

// DOT2: the original chains dot2 z,y,x for the shA edges and x,z,y for the shB edges.
#define DOT2_ZYX float dot2 = dv.z * Bn[2]; dot2 = dv.y * Bn[1] + dot2; dot2 = dv.x * Bn[0] + dot2;
#define DOT2_XZY float dot2 = dv.x * Bn[0]; dot2 = dv.z * Bn[2] + dot2; dot2 = dv.y * Bn[1] + dot2;
#define RECORD(DOT2) \
    { \
        Vec3 va = ((CPointVel*)this)->PointVel(hit); \
        Vec3 vb = ((CPointVel*)other)->PointVel(hit); \
        va += v1; \
        vb += v2; \
        Vec3 dv = va; dv.x = va.x - vb.x; dv.y = va.y - vb.y; dv.z = va.z - vb.z; \
        float dot = dv.z * An[2]; dot = dv.y * An[1] + dot; dot = dv.x * An[0] + dot; \
        if (*(unsigned int*)&dot & 0x80000000) { \
            c1->tri = A; \
            c1->pt.x = hit.x; c1->pt.y = hit.y; c1->pt.z = hit.z; \
            c1->n.x = An[0]; c1->n.y = An[1]; c1->n.z = An[2]; \
            c1->v.x = dv.x; c1->v.y = dv.y; c1->v.z = dv.z; \
            Scale(c1->v, f1); \
            c1++; \
            B1(this)->cnt = B1(this)->cnt + 1; \
        } \
        if (flag != 0) { \
            dv = -dv; \
            DOT2 \
            if (*(unsigned int*)&dot2 & 0x80000000) { \
                c2->tri = B; \
                c2->pt.x = hit.x; c2->pt.y = hit.y; c2->pt.z = hit.z; \
                c2->n.x = Bn[0]; c2->n.y = Bn[1]; c2->n.z = Bn[2]; \
                c2->v.x = dv.x; c2->v.y = dv.y; c2->v.z = dv.z; \
                Scale(c2->v, f2); \
                c2++; \
                B1(other)->cnt = B1(other)->cnt + 1; \
            } \
        } \
        hits++; \
    }

// Point times a 3x3 row-vector matrix (rows 0x10 apart) plus translation t, as hand-written x87 (inline assembler in the original).
inline void XformT(float* o, const float* p, const float* m, const float* t)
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

struct Sph {
    float x, y, z, r;
    int Contains(const float* p, float extra) const
    {
        float rr = extra + r;
        struct V { int x; float y, z; } c;
        *(int*)&c.y = *(int*)&y;
        float rr2 = rr * rr;
        float dx = x - p[0];
        *(int*)&c.z = *(int*)&z;
        float dy = c.y - p[1];
        float dz = c.z - p[2];
        float d2 = dx * dx; d2 = dz * dz + d2; d2 = dy * dy + d2;
        return *(int*)&d2 <= *(int*)&rr2;
    }
};
struct SphC {
    float x, y, z, r;
    ~SphC() {}
    int Contains(const float* p, float extra) const
    {
        float rr = extra + r;
        float rr2 = rr * rr;
        float dx = x - p[0];
        float dy = y - p[1];
        float dz = z - p[2];
        float d2 = dx * dx; d2 = dz * dz + d2; d2 = dy * dy + d2;
        return *(int*)&d2 <= *(int*)&rr2;
    }
};
static inline unsigned int Mask(int* cell, Plane* planes)
{
    unsigned int m = *cell;
    if (m == 0) {
        m = FUN_0041ba60((float*)planes, (float*)(cell + 1));
        *cell = m | 0x100;
        return m;
    }
    return m & 0x3f;
}
// NONMATCHING: RALLYTROPHY 0x41d7d0
// NONMATCHING: centre-point Xform x87 block (box+0x1c through mat, pos) now inline asm like the original; frame matches; rest (plane build, triangle loop, register/stack allocation) differs (5502 of 6021 bytes, 5419 differing).
// Tried 2026-10-31: plane n/d via Vec3 view with the original d sum load order, Vec3 cc/p + 2 dead Vec3 (EH state 3), rad next to cc, cull compare as int bits (dx*dx+dz*dz+dy*dy) 1399->1348 insns; still differs: this/box register roles (orig ebx/esi), EH state-0 store before plane ctor, temps at -0xd0/-0xe0, loop induction vars, frame 0x284.
// Tried 2026-11-01 re-pass: x87 stream now identical to the original (532 ops): contact dots are z,y,x order, plane2 d is x,y,z, both cull sums are x,z,y chained, dd compare as int bits, dv built field-wise with dot chained, v1/v2 velocities copied as ints; 1348->1323 insns; still differs: this/box register roles, frame 0x284 vs 0x278, EH states, temps at -0xd0/-0xe0, loop induction vars.
// Pass 2026-11-13: this=ebx/box=esi via direct this->mat/pos paths (no row/pos aliases); dv = -dv in place (6 unary-minus temps like the original); A->n kept in An; contact v/pt copied int/member-wise (struct copies made &c->pt induction vars); no cx/cy/cz locals; tmp declared after q. 1348 -> 1058 insns differ, size 5700 -> 5842 of 6021. Still differs: An/B-pointer register roles (orig edi=An, ebx=c1, esi=c2, B pointers on stack), plane-stage load scheduling, frame 0x278 vs 0x284.
// Pass 2026-11-16: inlined Sph/SphC::Contains (setle returns, S414Sphere form) for both sphere culls, Edge `!= DAT` on shA e[1]/e[2], c1 declared after v1/v2, Mask() helper for the vertex-mask cells; 1058 -> 874 insns differ, size 5842 -> 5898 of 6021. Still differs: cull loop counts down (orig keeps i + ntris spilled), c1/c2 register roles, EH state store before plane ctor.
// Pass 2026-12-09 (rung 2, ~95 compiles): EH map now the original's (SphC gets an empty dtor = state 0; tmp/hit inside the Test block = states 14/15; v1/v2 declared after shA/shB), member-wise plane normals through a `m` row reference with parenthesised d sums (x87check: plane trees equal the original), Bn = B->n local (IV base +0x20 like the original), c1++ before the count increment; insdiff 1100 -> 952, size 5898 -> 5895. Open: (1) the original's c1/c2 velocity is stored then scaled from memory (int copies give that, but then the B induction pointer takes edi from An: insdiff 1530; float copies for both give c1=ebx/c2=esi/An=edi but size 5787, insdiff 762); (2) both cull loops count up in the original (ntris reloaded from a slot; ours count down: om->nTris bound, t++ and shared-counter forms all reversed); (3) va += v1 fadd operand order; (4) frame 0x280 vs 0x284.
// 2026-12-13 (iteration 123, rung 3b, ~45 compiles): cull loop 2 as `while (i < ntris) { t = &tris[i]; i++; }` (counts up like the original; differing bytes 5174 -> 4649), c2 declared before c1 (insdiff 1259 -> 1212 lines, size 5895 -> 5917). No effect: const float* row/pos pointers for the plane build (lever g), int copies of c2 pt/n, unsigned/!= bounds, om->nTris bound, declaration swaps of hits/gen/head/tail/f1/f2, k-count-up inner loop (worse). Worse: int copy of c2->v (insdiff 2050), Mask as a j-loop (size 5835, 1254), float copies of c1->v (size 5787 but insdiff 1222, drops the stored-then-scaled reload the original has). Open: loop 1 (zeroing) still counts down while the original keeps ntris in a stack slot and counts up; c1/c2/An register roles.
// Merge review 2026-12-13: merged only the up-counting cull loop 2 and c2 declared before c1 (natural): 5917 bytes, 4782
// differing, insdiff --norm 941 -> 908 by the merger's count. The agent's int-bit copies of c2->pt/n (puns) and the mp/pp row
// pointers were NOT merged (not exact).
// 2026-12-14 (iteration 150, rung 3b, ~65 compiles): size 5917 -> 6016 of 6021 (-104 -> -5), insdiff --norm 1212 -> 923 lines, differing bytes 4782 -> 4780. Kept (natural): contact velocities copied as floats then scaled in place by a file-local Scale(Vec3&, float) (the original stores v then fmuls it from memory: closes the -18 bytes per c2 record and drops the c1 int puns; c1 pt/v puns removed too, same code), c1 record in the c2 order tri/pt/n/v (c1 stores now as the original), `va += v1` (same code), v1/v2 by Vec3 copy of the typed vel field and Transform(&mat[0][0], pos) (no FL offsets left but 0x130), Mask() in the sibling VertMask two-return form with `c = M0; c &= M1; c &= M2;` (orig: one c slot, `and` test). Alternative (not kept, size farther): `CTri* A = head;` plus c1 declared before c2 (the original computes A, c1, c2 in that order): 6000 bytes, 917 lines, 4461 differing, but `other` then leaves esi during the cull (-27 bytes there). Tried, no gain: `c2->v = dv` / `c2->pt = hit` / `c1->v = dv` struct copies (strength-reduced &c->v IVs, 6085+), int copy of c2->v (Bn takes edi), shB.Init/Test via B->n, no Bn/An locals, a2..a0 declaration order, cnt++ before c2++, mass sum commuted (same code), plane-0 term orders (VC6 still loads the z term first), `(c & M2) == 0` (test instead of and), int Mask. Probe: passing &ntris to a call makes both cull loops count up with ntris reloaded each pass exactly like the original, so the original's ntris looks address-taken/escaped (an inline `int&` helper or a volatile pointer does not do it). Left: cull loops count down, plane d term order, c2 record store schedule, mask result merge (orig converges in eax and stores c after the join), tm/this register roles in the setup.
// 2026-12-14 (iteration 151, rung 3b, ~65 compiles): size 6016 -> 6018 of 6021 (-5 -> -3), differing bytes 4780 -> 3697, insdiff --norm 923 -> 810 lines. Kept (natural): plane d as accumulated sums `d = N.x * p.x; d += ...; d += ...` (lever c; every plane now loads the x term first like the original, and plane 4 is (x + z) + y as its instructions show; alone 923 -> 807 lines), `CTri* A = head;` declared after v1 with `for (; A != 0; ...)` (the original copies head to A before hits/gen: frame slots of the Bn IV/f2 now as the original, 3697 bytes). ntris escape (lead 1): no visible `&ntris` in the original (its slot -0x58 is shared with b2), but synthetic probes show VC6 keeps a count-up loop with ntris reloaded each pass ONLY when ntris's address escapes to a real call, and a dead one is enough: `if (0) Probe(&ntris);` gives the original's zero loop instruction for instruction (inline out-param helpers, references, asm reads, struct members, redefinitions, i used after the loop all still reverse). Best steered variant (scratch/v_probe.cpp in the iteration-151 workspace): that dead escape plus `CTri* A = head;` and c1 before c2 ahead of the contact pointers: 6031 bytes, 621 lines (cull loop and t=ebx/other=esi roles as the original; for-loop or t++ cull forms are worse there). Tried, no gain: single-exit Mask (m or separate r), `(M0 & M1 & M2) == 0`, reversed Mask branch, `int c`, c1/c2 record store orders (4 each), hits/gen swap, A = head at other positions, c1 before c2 (6000 bytes). Left: the natural source of the ntris escape, c2 record store schedule (31 lines x6), mask merge register, head shares hits (orig: gen), this slot -0x24 vs -0x20.
// Merge review 2026-12-14 (iteration 151): merged. The plane-d accumulated sums are one uniform form for all six planes (the file's own d2 accumulator idiom), and their x, z, y grouping follows the original's instructions (plane 4 regroups from x + (z + y) to (x + z) + y as the original computes it). The dead `if (0) Probe(&ntris)` variant (621 lines) is a lead only: scratchpad leads/u40a850body_41d7d0_probe_621.cpp.
// 2026-12-14 (iteration 155, rung 3b, ~12 compiles): no gain, nothing kept. ntris escape: the original's ntris load/store happens right after om->Transform and its slot is shared with b2, so no real call takes its address; tried `const int`, `int* pn = &ntris` bound read through the pointer, ntris read before Transform, zero loop as `while (i < ntris) { z = &tris[i]; i++; }` and as `for (...; i++, z++)` with a separate z pointer, separate for-scoped i/j for the two loops (size 6001, insdiff 433 lines vs 461 but bytes 4612: farther from 6021, not kept), hits/gen declaration swap: the zero loop still counts down. Slot finding: the original keeps hits at ebp-0x38 and head shares gen's slot (-0x3c); ours puts head with hits at -0x1c and A in -0x34, which pushes f1/f2 and this one slot down (this -0x24 vs -0x20). Left: the ntris source, this slot, head/gen sharing.
int U40A850Body::FUN_0041d7d0(U40A850Body* other, int flag)
{
    float* bx = (float*)box;
    if (bx == 0) {
        return 0;
    }
    SphC cc;
    Plane planes[6];
    ScenePoint p;
    Vec3 q;
    XformT(&cc.x, bx + 7, &this->mat[0][0], this->pos);
        cc.r = bx[10];
    {
        const Vec3& m = *(Vec3*)&this->mat[2][0];
        p = *(ScenePoint*)&(bx[3] * m) + *(ScenePoint*)&this->pos[0];
        Vec3& N = *(Vec3*)planes[0].n;
        N.x = m.x;
        N.y = m.y;
        N.z = m.z;
        float d = N.x * p.x; d += N.z * p.z; d += N.y * p.y;
        planes[0].d = d;
    }
    {
        const Vec3& m = *(Vec3*)&this->mat[2][0];
        p = *(ScenePoint*)&(bx[6] * m) + *(ScenePoint*)&this->pos[0];
        Vec3& N = *(Vec3*)planes[1].n;
        N = -m;
        float d = N.x * p.x; d += N.z * p.z; d += N.y * p.y;
        planes[1].d = d;
    }
    {
        const Vec3& m = *(Vec3*)&this->mat[0][0];
        p = *(ScenePoint*)&(bx[1] * m) + *(ScenePoint*)&this->pos[0];
        Vec3& N = *(Vec3*)planes[2].n;
        N.x = m.x;
        N.y = m.y;
        N.z = m.z;
        float d = N.x * p.x; d += N.y * p.y; d += N.z * p.z;
        planes[2].d = d;
    }
    {
        const Vec3& m = *(Vec3*)&this->mat[0][0];
        p = *(ScenePoint*)&(bx[4] * m) + *(ScenePoint*)&this->pos[0];
        Vec3& N = *(Vec3*)planes[3].n;
        N = -m;
        float d = N.x * p.x; d += N.z * p.z; d += N.y * p.y;
        planes[3].d = d;
    }
    {
        const Vec3& m = *(Vec3*)&this->mat[1][0];
        p = *(ScenePoint*)&(bx[2] * m) + *(ScenePoint*)&this->pos[0];
        Vec3& N = *(Vec3*)planes[4].n;
        N.x = m.x;
        N.y = m.y;
        N.z = m.z;
        float d = N.x * p.x; d += N.z * p.z; d += N.y * p.y;
        planes[4].d = d;
    }
    {
        const Vec3& m = *(Vec3*)&this->mat[1][0];
        p = *(ScenePoint*)&(bx[5] * m) + *(ScenePoint*)&this->pos[0];
        Vec3& N = *(Vec3*)planes[5].n;
        N = -m;
        float d = N.x * p.x; d += N.z * p.z; d += N.y * p.y;
        planes[5].d = d;
    }

    // cull the other body's triangles against this body's box
    ColModel* om = *B1(other)->model;
    om->Transform(&other->mat[0][0], other->pos);
    CTri* tris = (CTri*)om->tris;
    int ntris = om->nTris;
    int i;
    for (i = 0; i < ntris; i++) {
        *tris[i].v[0] = 0; *tris[i].v[1] = 0; *tris[i].v[2] = 0;
        *tris[i].e[0] = 0; *tris[i].e[1] = 0; *tris[i].e[2] = 0;
    }
    CTri* head = 0;
    CTri* tail = 0;
    i = 0; while (i < ntris) {
        CTri* t = &tris[i]; i++;
        int near1 = cc.Contains(t->c, t->r);
        if (near1) {
            unsigned int c = Mask(t->v[0], planes);
            c &= Mask(t->v[1], planes);
            c &= Mask(t->v[2], planes);
            if (c == 0) {
                t->next = 0;
                if (head != 0) {
                    tail->next = t;
                } else {
                    head = t;
                }
                tail = t;
            }
        }
    }
    if (head == 0) {
        return 0;
    }

    // this body's triangles against the surviving ones
    ColModel* tm = *B1(this)->model;
    tm->Transform(&this->mat[0][0], this->pos);
    tm->ClearInts();
    DAT_00508510.Init();
    CShape shA, shB;
    CContact* c2 = B1(other)->contacts + B1(other)->cnt;
    CContact* c1 = B1(this)->contacts + B1(this)->cnt;
    Vec3 v1 = *(Vec3*)this->vel;
    CTri* A = head;
    int hits = 0;
    int gen = 1;
    Vec3 v2 = *(Vec3*)other->vel;
    float f = DAT_004e1348 / (FL(this, 0x130) + FL(other, 0x130));
    float f1 = FL(this, 0x130) * f;
    float f2 = FL(other, 0x130) * f;
    for (; A != 0; A = A->next, gen++) {
        CTri* bt = (CTri*)tm->tris;
        float* An = A->n;
        float* a0 = (float*)(A->v[0] + 1);
        float* a1 = (float*)(A->v[1] + 1);
        float* a2 = (float*)(A->v[2] + 1);
        shA.Init(a0, a1, a2, An, A->d);
        for (int k = tm->nTris; k != 0; k--, bt++) {
            CTri* B = bt;
            int near2 = ((Sph*)A)->Contains(B->c, B->r);
            if (near2) {
                float* b0 = (float*)(B->v[0] + 1);
                float* b1 = (float*)(B->v[1] + 1);
                float* b2 = (float*)(B->v[2] + 1);
                float* Bn = B->n;
                if (shA.Test(b0, b1, b2, Bn, B->d)) {
                    Vec3 hit;
                    Vec3 tmp;
                    if ((int)*B->e[0] != gen && shA.Edge(b0, b1, (float*)&hit, (float*)&tmp) < DAT_004e1348) {
                        *B->e[0] = gen;
                        RECORD(DOT2_ZYX)
                    }
                    if ((int)*B->e[1] != gen && shA.Edge(b1, b2, (float*)&hit, (float*)&tmp) != DAT_004e1348) {
                        *B->e[1] = gen;
                        RECORD(DOT2_ZYX)
                    }
                    if ((int)*B->e[2] != gen && shA.Edge(b2, b0, (float*)&hit, (float*)&tmp) != DAT_004e1348) {
                        *B->e[2] = gen;
                        RECORD(DOT2_ZYX)
                    }
                    shB.Init(b0, b1, b2, Bn, B->d);
                    if (DAT_00508510.Find((unsigned int)B, (int)A->e[0]) == 0 &&
                        shB.Edge(a0, a1, (float*)&hit, (float*)&tmp) < DAT_004e1348) {
                        DAT_00508510.Insert((unsigned int)B, (int)A->e[0]);
                        RECORD(DOT2_XZY)
                    }
                    if (DAT_00508510.Find((unsigned int)B, (int)A->e[1]) == 0 &&
                        shB.Edge(a1, a2, (float*)&hit, (float*)&tmp) < DAT_004e1348) {
                        DAT_00508510.Insert((unsigned int)B, (int)A->e[1]);
                        RECORD(DOT2_XZY)
                    }
                    if (DAT_00508510.Find((unsigned int)B, (int)A->e[2]) == 0 &&
                        shB.Edge(a2, a0, (float*)&hit, (float*)&tmp) < DAT_004e1348) {
                        DAT_00508510.Insert((unsigned int)B, (int)A->e[2]);
                        RECORD(DOT2_XZY)
                    }
                }
            }
        }
    }
    return hits;
}
