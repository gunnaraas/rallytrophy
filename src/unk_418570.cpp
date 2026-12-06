// Collision triangle tree and sphere-query collector (0x418570-0x419be0).
#include "unk_418570.h"
#include <math.h>

extern "C" void* fun_004c1276(int bytes);
extern "C" void fun_004bd000(void* p);
extern "C" float fun_004b3800(float* p, float* org, float* e1, float* e2, float* out); // closest point on triangle, returns dist^2
float TriClosest4b(float* p, float* org, float* e1, float* e2, float* out); // C++ linkage: may throw, unlike the extern "C" original name
#pragma comment(linker, "/alternatename:?TriClosest4b@@YAMPAM0000@Z=_fun_004b3800")
extern float DAT_004e134c, DAT_004e1348;
extern Tri* DAT_00508500;
struct V3p { float x, y, z; };
struct V3Diff { float x, y, z; float* Sub(float* out, const float* o) const; }; // 0x414330

// FUNCTION: RALLYTROPHY 0x418570
void TriNode::FitAll(TriMesh* m)
{
    TriNode* n = this;
    do {
        n->FitBox(m);
        n->Fit2(m);
        if (n->child != 0) {
            n->child->FitAll(m);
        }
        n = n->sibling;
    } while (n != 0);
}

// Fits the node box around the vertices of the triangles in its index list.
// FUNCTION: RALLYTROPHY 0x4185b0
void TriNode::FitBox(TriMesh* m)
{
    Tri* tris = m->tris;
    TVert* first = tris[idx[0]].v[0];
    mn[0] = first->x;
    mn[1] = first->y;
    mn[2] = first->z;
    mx[0] = first->x;
    mx[1] = first->y;
    mx[2] = first->z;
    for (int i = 0; i < count; i++) {
        Tri* t = &tris[idx[i]];
        for (int k = 0; k < 3; k++) {
            TVert* v = t->v[k];
            if (v->x < mn[0]) {
                mn[0] = v->x;
            } else if (v->x > mx[0]) {
                mx[0] = v->x;
            }
            if (v->y < mn[1]) {
                mn[1] = v->y;
            } else if (v->y > mx[1]) {
                mx[1] = v->y;
            }
            if (v->z < mn[2]) {
                mn[2] = v->z;
            } else if (v->z > mx[2]) {
                mx[2] = v->z;
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4186b0
TriNode* TriNode::Ctor()
{
    Init();
    return this;
}

// FUNCTION: RALLYTROPHY 0x4186c0
void TriNode::Dtor()
{
    fun_004bd000(idx);
    Free();
}

// FUNCTION: RALLYTROPHY 0x4186e0
bool TriNode::Build(TriMesh* m)
{
    int n = m->count;
    count = n;
    short* p = (short*)fun_004c1276(n * 2);
    idx = p;
    int i = 0;
    if (0 < n) {
        do {
            *p = (short)i;
            i++;
            p++;
        } while (i < n);
    }
    FitAll(m);
    return child != 0;
}

#define IN_BOX(t, s) \
    (!((t)->v[((s) >> 2) & 3]->x < mn[0]) && (t)->v[(s) & 3]->x <= mx[0] && \
     !((t)->v[((s) >> 6) & 3]->y < mn[1]) && (t)->v[((s) >> 4) & 3]->y <= mx[1] && \
     !((t)->v[((s) >> 10) & 3]->z < mn[2]) && (t)->v[((s) >> 8) & 3]->z <= mx[2])
#define IN_BOX_XZY(t, s) \
    (!((t)->v[((s) >> 2) & 3]->x < mn[0]) && (t)->v[(s) & 3]->x <= mx[0] && \
     !((t)->v[((s) >> 10) & 3]->z < mn[2]) && (t)->v[((s) >> 8) & 3]->z <= mx[2] && \
     !((t)->v[((s) >> 6) & 3]->y < mn[1]) && (t)->v[((s) & 0x30) >> 4]->y <= mx[1])

// std::vector<Tri*> as Walk uses it: push_back expands VC6's insert(end(), 1, x) inline, with _Construct,
// _Ucopy, _Ufill, _Destroy and size() left as calls (0x403140, 0x424320, 0x424350, 0x403130, 0x414460).
struct HitVec {
    char alloc;
    Tri** first;
    Tri** last;
    Tri** end;
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
    unsigned int SizeCall() const;                     // 0x414460
    Tri** Ucopy(Tri** f, Tri** l, Tri** d);            // 0x424320
    void Ufill(Tri** d, unsigned int n, Tri* const& x); // 0x424350
    void Destroy(Tri** f, Tri** l);                    // 0x403130
    void PushBack(Tri* const& x)
    {
        Tri** P = last;
        if ((unsigned int)(end - last) < 1) {
            unsigned int N = Size() + (1 < Size() ? Size() : 1);
            int An = (int)N;
            if (An < 0)
                An = 0;
            Tri** S = (Tri**)operator new(An * sizeof(Tri*));
            Tri** Q = S;
            for (Tri** F = first; F != P; ++Q, ++F)
                ConstructPtr(Q, *F);
            ConstructPtr(Q, x);
            Ucopy(P, last, Q + 1);
            Destroy(first, last);
            operator delete(first);
            end = S + N;
            last = S + SizeCall() + 1;
            first = S;
        } else if ((unsigned int)(last - P) < 1) {
            Ucopy(P, last, P + 1);
            Ufill(last, 1 - (last - P), x);
            for (Tri** F = P; F != last; ++F)
                *F = x;
            last += 1;
        } else {
            Ucopy(last - 1, last, last);
            Tri** B = last;
            Tri** E = last - 1;
            while (P != E)
                *--B = *--E;
            for (Tri** F = P; F != P + 1; ++F)
                *F = x;
            last += 1;
        }
    }
    static void ConstructPtr(Tri** p, Tri* const& v);  // 0x403140 (std::_Construct, cdecl)
};

// FUNCTION: RALLYTROPHY 0x418760
void TriCollector::Walk(TriNode* n)
{
    while (n->mn[0] <= mx[0]) {
        if (!(n->mn[1] <= mx[1])) return;
        if (!(n->mn[2] <= mx[2])) return;
        if (n->mx[0] < mn[0]) return;
        if (n->mx[1] < mn[1]) return;
        if (n->mx[2] < mn[2]) return;
        if (n->child == 0) {
            if (n->count > 0) {
                short* ip = n->idx;
                int c = n->count;
                do {
                    int k = *ip;
                    if (DAT_00508500[k].id < limit) {
                        Tri* t = &DAT_00508500[k];
                        int s = t->sel;
                        if (IN_BOX(t, s))
                            { Tri* hit = t; ((HitVec*)&hits)->PushBack(hit); }
                    }
                    ip++;
                } while (--c != 0);
            }
            return;
        }
        Walk(n->child);
        n = n->sibling;
    }
}

// FUNCTION: RALLYTROPHY 0x418a70
// reason: first draft; unchecked against original
void TriCollector::Gather(TriMesh* m)
{
    TriNode* root = m->root;
    if (root != 0) {
        DAT_00508500 = m->tris;
        Walk(root->child);
        Walk(root->sibling);
        return;
    }
    Tri* t = m->tris;
    int c = m->count;
    for (; c != 0; c--) {
        if (t->id < limit && IN_BOX_XZY(t, t->sel)) {
            InsN(hits.end(), 1, &t);
        }
        t++;
    }
}

#include <string>
#include <math.h>
#include "unk_418b90.h"
#include "unk_418570.h"

extern float DAT_004e134c, DAT_004e138c, DAT_004e1408, DAT_004e1348;
extern "C" char __cdecl fun_004b3ee0(float* pt, float* n, float* a, float* b, float* c); // point in triangle
extern "C" char __cdecl fun_004b4090(float* org, float* dir, float r, float* a, float* b, float* t, float* hit); // sphere vs edge

struct SphY { Vec3 c; float d; ~SphY() {} };
struct EmptyD { ~EmptyD() {} };
struct SphX { Vec3 c; float d; SphX(const Vec3& p, float r) : c(p) { d = r; } ~SphX() {} };
// NONMATCHING: RALLYTROPHY 0x418b90
// reason: register rotation in loop 1 (this/begin/first in esi/edi/ebp) and the prologue schedule; EH map, frame and control flow match
// Tried 2026-10-31: original builds dead Vec3 e1/e2/e3 edge vectors, a dead bounding sphere (struct with dtor), Vec3 mn/mx/q locals (all added, 423->322); still differs in regalloc: original keeps this/esi, org/ebx, chain/ebp and spills i,p to [esp+0x18]/[0x14]; tried volatile self, head/chain reorder, first/last order (no effect).
// Tried 2026-11-01 re-pass: float sums re-checked against asm (d2, plane num/den dots, normal length fixed to the original association; dead e3 = b-c); 322->326 insns differ is the cost of correct sums. d2 as double/volatile, bestT/chain/edge split decls, e1/e2 order, for-loop, folded operator chain: no gain; d2 stays on the x87 stack in the original (fcom then fsqrt) while ours spills it.
// Pass 2026-11-13 (r6418b90): 307 -> 253 insns differ (2140 -> 2157 bytes): hit test as if(fun) hit else edges (block layout), loop-2 iterates `volatile first` (orig keeps first/t in one [esp+0x10] slot, reloaded), loop bound hits.size() w/o p!=0, `Vec3 sm; sm = ...` default-ctor form. Rejected: non-volatile t (size 2059 but 373 insns), ScenePoint types (same bytes, only symbol names differ), mn/mx/bestT decl moves, extra self ptr, rv/else return shape.
// Pass 2026-11-16 (r29): 253 -> 251 insns differ (size unchanged 2157): `first = 0` declared before `Vec3 e`, chain test flipped to `if (chain == 0) first = t, chain = t; else last->next = t;`. Rejected: nesting/rv/else forms for the early return (epilogue still cloned), per-iteration `t = first` local (size 2085 but 312-352 insns: regalloc org/dir/t shuffles), chain/last decl moves, num-before-den.
// Pass 2026-11-17 (Q): 251 -> 199 insns differ (2138 -> 2124 bytes): `Vec3 sm; sm.x = org[0]; sm.x += e.x; sm.y = org[1]; sm.z = org[2]; sm.y += e.y; sm.z += e.z;` (x added on the x87 stack, y/z via int copy) matches the orig sum sequence. Rejected: ctor form Vec3 sm(org+e) (z,y,x order), operand swaps (canonicalised), sph.c per-component/reordered (orig keeps sm.x on x87 stack, stores sph.c.x last: unresolved).
// Round 2 (Q): 199 -> 181 insns (2124 bytes): `Vec3 mn, mx;` per-component org copies, `CTri* chain = 0;` declared before `first`, `p = hits.begin()` before the loop. Rejected: sph.c.x last via helpers (HalfCS/SC), chained/temp hx forms, int-copy sm forms, non-volatile first (2051 bytes but 361 insns).
// 2026-12-06 (rung 10): 2124 -> 2053 bytes (orig 2054), 1178 -> 1097 differing, 181 -> 103 insns differ; volatile and the second `chain` list variable gone. Evidence: the original stores `first` to its slot AND keeps it in ebp in loop 1 (`mov [esp+0x10],edx; mov ebp,edx`), and loop 2's entry jumps past the `mov ebp,[esp+0x10]` reload, so ebp and the slot are ONE variable that VC6 enregisters in loop 1 and keeps in memory in loop 2 (org wins ebx there). A diagnostic with extra org uses reproduced exactly that split; the natural lever is fewer `first` uses: `Vec3& n = first->n;` for the plane dots/q/point test. Also: `continue` exits in both loops, `num = first->d - num;` (fsubr), e3 = c - b (original order), `Vec3 e = org + dir * bestT` (temp passed straight to operator+), `bestT, bestTri, edge, hit` / `bestTri = first; edge = k;` store order. Open: callee-saved rotation in loop 1 (original this=esi, begin=edi, first=ebp; ours first=esi, this=edi, begin=ebp) and the prologue schedule it drags, tail `inv` kept on the FPU, edge loaded early at loop exit. Rejected: cc/ctor forms for sm/mn/mx (they drop org uses and give first ebx again: 173-385 insns), first declared after the loop-1 iterator (375), separate loop-2 iterator t (375), inline Append(first,last,t) and &first (no effect), m0..m2 mark pointers (no effect).
// Old history:
// reason: first draft; original frame 0xc4 keeps all pseudocode locals (no reuse), 0x418b90 EH states for Vec3 temps differ
float SweepQuery::Cast(float r, float* org, float* dir, float* outPt, float* outN)
{
    float d2 = dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2];
    if (d2 == DAT_004e134c)
        return ((TriCollector*)this)->Closest(r, org, outPt, outN);
    Vec3 e = *(Vec3*)org; e += *(Vec3*)dir;
    Vec3 dv = *(Vec3*)dir;
    SphY sph;
    Vec3 sm; sm.x = org[0]; sm.x += e.x; sm.y = org[1]; sm.z = org[2]; sm.y += e.y; sm.z += e.z;
    sm.x *= 0.5f; sm.y *= 0.5f; sm.z *= 0.5f;
    sph.c = sm; sph.d = (float)sqrt(d2) * 0.5f + r;
    CTri* first = 0;
    CTri* last = 0;
    Vec3 mn, mx; mn.x = org[0]; mn.y = org[1]; mn.z = org[2]; mx.x = org[0]; mx.y = org[1]; mx.z = org[2];
    if (e.x < mn.x) mn.x = e.x; else if (e.x > mx.x) mx.x = e.x;
    if (e.y < mn.y) mn.y = e.y; else if (e.y > mx.y) mx.y = e.y;
    if (e.z < mn.z) mn.z = e.z; else if (e.z > mx.z) mx.z = e.z;
    mn.x -= r; mn.y -= r; mn.z -= r;
    mx.x += r; mx.y += r; mx.z += r;
    unsigned i = 0;
    CTri** p = hits.begin();
    for (; i < hits.size(); i++, p++) {
        CTri* t = *p;
        if (dv.z * t->n.z + dv.y * t->n.y + dv.x * t->n.x >= DAT_004e1408)
            continue;
        unsigned s = t->sel;
        if (t->v[(s >> 6) & 3]->y < mn.y || t->v[(s >> 4) & 3]->y > mx.y)
            continue;
        if (t->v[(s >> 2) & 3]->x < mn.x || t->v[s & 3]->x > mx.x)
            continue;
        if (t->v[(s >> 10) & 3]->z < mn.z || t->v[(s >> 8) & 3]->z > mx.z)
            continue;
        *t->e[0] = 0;
        *t->e[1] = 0;
        *t->e[2] = 0;
        t->next = 0;
        if (first == 0)
            first = t;
        else
            last->next = t;
        last = t;
    }
    head = first;

    float bestT = 1.0f;
    int edge = -1;
    CTri* bestTri = 0;
    Vec3 hitPtV;
    EmptyD z7;
    for (; first != 0; first = first->next) {
        Vec3& n = first->n;
        float den = n.z * dir[2];
        den = n.y * dir[1] + den;
        den = n.x * dir[0] + den;
        float num = n.y * org[1];
        num = n.z * org[2] + num;
        num = n.x * org[0] + num;
        num = first->d - num;
        float tt = (num + r) / den;
        if (tt < DAT_004e134c || tt >= bestT)
            continue;
        TVert* c = first->v[2];
        TVert* a = first->v[0];
        TVert* b = first->v[1];
        float* pa = &a->x;
        float* pb = &b->x;
        float* pc = &c->x;
        Vec3 e1(*(Vec3*)pb);
        e1 -= *(Vec3*)pa;
        Vec3 e2(*(Vec3*)pc);
        e2 -= *(Vec3*)pa;
        Vec3 e3(*(Vec3*)pc);
        e3 -= *(Vec3*)pb;
        Vec3 q(*(Vec3*)org);
        q += *(Vec3*)dir * tt;
        q -= n * r;
        if (fun_004b3ee0(&q.x, &n.x, pa, pb, pc)) {
            bestT = tt;
            bestTri = first;
            edge = 0;
            hitPtV.x = q.x; hitPtV.y = q.y; hitPtV.z = q.z;
        } else {
            if (*first->e[0] == 0) {
                *first->e[0] = 1;
                if (fun_004b4090(org, dir, r, pa, pb, &bestT, &hitPtV.x)) { bestTri = first; edge = 1; }
            }
            if (*first->e[1] == 0) {
                *first->e[1] = 1;
                if (fun_004b4090(org, dir, r, pb, pc, &bestT, &hitPtV.x)) { bestTri = first; edge = 2; }
            }
            if (*first->e[2] == 0) {
                *first->e[2] = 1;
                if (fun_004b4090(org, dir, r, pc, pa, &bestT, &hitPtV.x)) { bestTri = first; edge = 3; }
            }
        }
    }

    if (outPt != 0) {
        outPt[0] = hitPtV.x; outPt[1] = hitPtV.y; outPt[2] = hitPtV.z;
        if (outN != 0) {
            if (edge == -1) {
                outN[0] = 0.0f; outN[1] = 0.0f; outN[2] = 0.0f;
            } else if (edge == 0) {
                outN[0] = bestTri->n.x; outN[1] = bestTri->n.y; outN[2] = bestTri->n.z;
            } else {
                Vec3 e = *(Vec3*)org + *(Vec3*)dir * bestT;
                float vx = e.x - outPt[0], vy = e.y - outPt[1], vz = e.z - outPt[2];
                float inv = DAT_004e1348 / (float)sqrt(vz * vz + vy * vy + vx * vx);
                outN[0] = vx * inv; outN[1] = vy * inv; outN[2] = vz * inv;
            }
        }
    }
    return bestT;
}

// Query sphere: centre and radius, filled in after construction (declare-then-assign gives the original store order).
struct Sph419 { ScenePoint c; float d; Sph419() {} ~Sph419() {} };

// FUNCTION: RALLYTROPHY 0x4193a0
// 2026-12-05 (rung 10, exact): 962 -> 974 bytes, 901 -> 0 differing. Evidence: the unwind map (states 0 P, 1 lo, 2 hi, 3 res, 4 storage-less, 5-7 e1/e2/cp) and the original jump targets. Levers: `continue` exits instead of nested ifs/&& chain; `Sph419 P; P.c = pos; P.d = r;` and `ScenePoint lo, hi; lo = pos; hi = pos;` (declare-then-assign) for the prologue copies; `ScenePoint e1(*p1); e1 -= *pa;` copy-ctor form in the hit loop with pa/p1/p2 pointers up front (v1, v0, v2 load order); loop 1 as `i < hits.size(); i++, it++` with `if (headT == 0) headT = t; else tail->next = t;`; loop 2 walks headT itself (a separate `cur` moved `this` to ebx: 959 bytes); hit block `ret = 0; hit = 0; found = headT; res = cp;` (res copy last: serial eax copy); `ScenePoint res` replaces float cp[3] and an unused ScenePoint supplies state 4.
// Was: NONMATCHING, built 962 vs 974 bytes, 901 differing (history below).
// Pass 2026-11-13: 175 -> 120 insns differ (874 -> 962 bytes, orig 974): e1/e2 through hoisted ScenePoint* operands, out[] if/else flipped, rr used in compare, loop walks an explicit Tri** iterator (it++), lo/hi ScenePoint, cp as per-iteration ScenePoint copied to float cp[3]; open: register assignment (orig this in ecx, pos in ebp, begin in ebx, headT in edi), i/found/ret in dead param slots, e2 fsub scheduling around the call args.
// Tried 2026-11-04: original objects = P(0, ScenePoint at +0x60, r plain float at +0x6c), lo(1), hi(2) with ONE store (2) after hi, res(3, reuses lo's dead slot, receives cp on a hit and feeds out[]), spare(4, no storage), e1/e2/cp ScenePoints (5-7, stores merged to 7). Variants with res+spare+ScenePoint cp reproduce 0->4->7 numbering but the pre-loop `mov [state],2` never appears (VC6 drops state stores until the next throwing call; only a real call between hi and the loop keeps it) and insns differ rises 175->192; not adopted.
// Tried 2026-10-31: EH frame needs a throwing call (C++-linkage TriClosest4b via /alternatename, since extern "C" is nothrow), Sph419+Near419, plain V3p lo/hi, v>=lo compare flips, ScenePoint e1/e2 with -=; 218->175 but built 874 vs 974 bytes: original has EH states 2/4/7 (we get 0/1/3: two more function-scope dtor objects plus three in the loop), cp/out-copy layout and rr hoist still differ.
// Tried 2026-11-01: rr reuse, ScenePoint lo/hi/cp/res with dtors (extra EH states), lo/hi built from pos+-r ctor, lo/hi order swap, extra aa/spare dtor objects (14 variants, best 969 vs 974 bytes but ~190 insns differ); lo/hi prologue schedule and loop e1/e2 copy order stay misaligned and the 2/4/7 state numbering is not reached; far from 10 so no permute.
float TriCollector::Closest(float r, float* pos, float* out, float* nrm)
{
    float rr = r * r;
    Sph419 P;
    P.c = *(ScenePoint*)pos;
    P.d = r;
    ScenePoint lo, hi;
    lo = *(ScenePoint*)pos;
    hi = *(ScenePoint*)pos;
    lo.x -= r;
    lo.y -= r;
    lo.z -= r;
    hi.x += r;
    hi.y += r;
    hi.z += r;
    Tri* headT = 0;
    Tri* tail = 0;
    unsigned i = 0;
    Tri** it = hits.begin();
    for (; i < hits.size(); i++, it++) {
        Tri* t = *it;
        float q = (r + t->r) * (r + t->r);
        float dx = P.c.x - t->cx, dy = P.c.y - t->cy, dz = P.c.z - t->cz;
        float d2 = dx * dx + dy * dy + dz * dz;
        if (*(int*)&d2 > *(int*)&q)
            continue;
        unsigned s = t->sel;
        if (t->v[(s >> 2) & 3]->x < lo.x || t->v[s & 3]->x > hi.x)
            continue;
        if (t->v[(s >> 6) & 3]->y < lo.y || t->v[(s >> 4) & 3]->y > hi.y)
            continue;
        if (t->v[(s >> 10) & 3]->z < lo.z || t->v[(s >> 8) & 3]->z > hi.z)
            continue;
        t->next = 0;
        if (headT == 0) {
            headT = t;
        } else {
            tail->next = t;
        }
        tail = t;
    }
    head = headT;
    float ret = 1.0f;
    int hit = -1;
    Tri* found = 0;
    ScenePoint res;
    ScenePoint unused; // fakematch: the original unwind map has a storage-less destructible local here (EH state 4)
    for (; headT != 0; headT = headT->next) { // walks the list variable itself, as the original (one register)
        ScenePoint* pa = (ScenePoint*)&headT->v[0]->x;
        ScenePoint* p1 = (ScenePoint*)&headT->v[1]->x;
        ScenePoint* p2 = (ScenePoint*)&headT->v[2]->x;
        ScenePoint e1(*p1);
        e1 -= *pa;
        ScenePoint e2(*p2);
        e2 -= *pa;
        ScenePoint cp;
        if (TriClosest4b(pos, &pa->x, &e1.x, &e2.x, &cp.x) <= rr) {
            ret = 0.0f;
            hit = 0;
            found = headT;
            res = cp;
            break;
        }
    }
    if (out != 0) {
        if (hit != -1) {
            if (hit == 0) {
                out[0] = res.x;
                out[1] = res.y;
                out[2] = res.z;
            }
        } else {
            out[0] = 0.0f;
            out[1] = 0.0f;
            out[2] = 0.0f;
        }
        if (nrm != 0) {
            if (hit == 0) {
                nrm[0] = found->nx;
                nrm[1] = found->ny;
                nrm[2] = found->nz;
            } else {
                nrm[0] = 0.0f;
                nrm[1] = 0.0f;
                nrm[2] = 0.0f;
            }
        }
    }
    return ret;
}

// FUNCTION: RALLYTROPHY 0x419770
// 2026-12-05 (rung 10, second pass, exact): 390 -> 0. The open `q bits in ebp / this in ecx` register problem was the control flow: `if (!ok) continue;` / `if (dp < 0) continue;` / `if (xa < lo.x || xb > hi.x) continue;` ... exits instead of nested ifs (each exit is an EH-state restore in the IL before tail merging, which changes the register weights), `ScenePoint dv(pos)`, `ScenePoint e1(*p1)`, `ScenePoint e2(*p2)` copy-constructed at first use (the dropped state store between copy and `-=` keeps the three int copies together before the first fld), and `Sph419 P; P.c = pos; P.d = r;` (serial one-register copy after the zero stores). lo/hi stay declare-then-assign (ctor forms: 114-143 differing).
// Was: NONMATCHING, 1130 = 1130 bytes, 390 differing (history below).
// 2026-12-05 (rung 10): 1128 -> 1130 bytes (size now exact), 956 -> 390 differing bytes. Levers: ScenePoint accumulator `s` (EH state 0; its inline dtor removes the ED::~ED call and gives the pop-before-je epilogue), declare-then-assign copies (`ScenePoint lo, hi; lo = pos; hi = pos; lo.x -= r...`, `ScenePoint dv, e1, e2;` at the top of the hit block, `e1 = *p1; e1 -= a`) replace all int-copy steering and give the original's slots, named bounds indices `ib`/`ia` (ebp use, i spilled to [esp+0x5c], First in ebx), `TVert* a = t->v[0]` read after the dv copy, d2 = dy*dy += dz*dz += dx*dx, tail l = yv*yv += x*x += zv*zv. Open: original loads the q bits into ebp right after `fstp q` and keeps `this` in ecx; ours folds `cmp ecx,[q]` and moves `this` to ebp (prologue then schedules the P copy before the zero stores). The if-form compare gets q into ebp but loses xor/setle (1122 bytes). Tried for q: named qb/db, unions, FloatBits/LE helpers (value/ref), (int&) casts, function-scope q/d2/ok, bool/int Near helpers, pointer views, operand swap (loads q early into ecx, slots swap): none.
// 2026-11-18: lo.x = pos[0]-r from the SOURCE with only y,z int-copied (`ScenePoint lo; lo.x = pos[0] - r; {int* d..; d[1]=sp[1]; d[2]=sp[2];} lo.y -= r; lo.z -= r;`), hi stays all-int-copy + `+= r`, dv likewise (x from source, y,z int-copied): raw 360 -> 314, norm 410 -> 380, size 1128 kept. The `ScenePoint lo(*(ScenePoint*)pos)` ctor form drops to 1088-1109 bytes (fuses y,z loads); sepC alone 358/382/1120; int-copy x too in dv 361/331/1132; e1/e2 int-copy+fsub per field worsens size (+26..+41); i kept in memory via address-taken pointer (compiler still enregisters), ED{unsigned i} member, or separate EI struct: slots shift but raw 375-444, not adopted. Remaining: i/n in memory (orig [esp+0x5c], P/rr/d2 slots 4 lower).
// 2026-11-18: ContactList-form tail (double zv/yv held, l=y*y+x*x then +z*z, zv=sqrt(l), float len, double k, float kf; also struct s, term orders) emits the held loads but fsqrt lands AFTER the fstp st(2)/st(0) pops: 410->416 norm, 360->366 raw, rejected. lo/hi as `ScenePoint lo(*(ScenePoint*)pos); lo.x = pos[0]-r;` (original's fld [edi]; fsub; int-copy y,z shape): norm 410->346 but raw 360->406, size 1096-1119, rejected (either one alone: 344/404).
// Pass 2026-11-16: size 1094 -> 1128 (orig 1130), differing bytes 1000 -> 944 (insns differ 164 -> 182, alignment shift): lo/hi copied as int bits then -= r (original int-copies pos, as P); open: original i in memory + q bits in ebp (ours i in ebx), no ED::~ED call at exit (local-class dtor never inlines; file-scope ED/Sph419 variants lose the 4th saved register: 204/197), pop-before-je epilogue, e1/e2/dv int-copy variants (+20 bytes, worse), tail sqrt keeps y,z on the FPU. Statement-order, while/for(;;) and struct-held i variants compile identically.
// Pass 2026-11-13: 170 -> 164 insns differ (1090 -> 1094 bytes, orig 1130): TriClosest4b call (as orig), x/y/z bounds as nested ifs with local float pairs (xb,xa loaded before the first compare, as the original's two-fld pattern); open: orig keeps i in memory and q bits in ebp (ours i in ebx, q in memory -> e1/e2/dv z-copies fuse), ss ScenePoint (no ED::~ED) always worse (205+), Near419 forceinline puts q in a reg but adds and eax,0xff/bool store (893 bytes differ but 184 insns).
// Tried 2026-11-04: original state 0 (ebp-0x94, zeroed x/y/z at esp+0x10..0x18) is the sum accumulator, not an empty ED: `ScenePoint ss` (+ qz dead volatile store for the 0x5c slot) gives the original 3/7/3 state stores and removes the ED::~ED call but 4th saved register (esi) is lost: 170->207 insns, not adopted.
// Tried 2026-11-01 re-pass: 220->170 insns differ (~30 variants): rewritten Closest-style (Sph419 P, ScenePoint lo/hi with lo.x = pos[0] - r, ED empty-dtor local first, float s[3], plane test dv.x = pos[0]-a->x with dot in the asm order z,y,x, int bit-compare of d2 vs q); frame 0x88 now matches. Still differs: q/d2 stack slots (orig q at 0x64, d2 at 0x6c, P at 0x70 vs ours one slot lower), shared xor-eax zero, dv.y/z int-copied then fsub in the original but fused here, bounds checks load vertex pointers up front in the original, e1/e2 int-copied first; too far for permute.
int TriCollector::Contact(float r, float* pos, float* a_, float* b, float* c, int* surf)
{
    ScenePoint s;
    float rr = r * r;
    s.x = s.y = s.z = 0.0f;
    Sph419 P;
    P.c = *(ScenePoint*)pos;
    P.d = r;
    ScenePoint lo, hi;
    lo = *(ScenePoint*)pos;
    hi = *(ScenePoint*)pos;
    lo.x -= r;
    lo.y -= r;
    lo.z -= r;
    hi.x += r;
    hi.y += r;
    hi.z += r;
    int n = 0;
    unsigned i = 0;
    for (; i < hits.size(); i++) {
        Tri* t = hits[i];
        float q = (r + t->r) * (r + t->r);
        float dx = P.c.x - t->cx, dy = P.c.y - t->cy, dz = P.c.z - t->cz;
        float d2 = dy * dy;
        d2 += dz * dz;
        d2 += dx * dx;
        int ok = *(int*)&d2 <= *(int*)&q;
        if (!ok)
            continue;
        ScenePoint dv(*(ScenePoint*)pos);
        TVert* a = t->v[0];
        dv -= *(ScenePoint*)&a->x;
        float dp = dv.z * t->nz;
        dp = dv.y * t->ny + dp;
        dp = dv.x * t->nx + dp;
        if (dp < DAT_004e134c)
            continue;
        unsigned s_ = t->sel;
        unsigned ib = s_ & 3, ia = (s_ >> 2) & 3;
        float xb = t->v[ib]->x;
        float xa = t->v[ia]->x;
        if (xa < lo.x || xb > hi.x)
            continue;
        ib = (s_ >> 4) & 3;
        ia = (s_ >> 6) & 3;
        float yb = t->v[ib]->y;
        float ya = t->v[ia]->y;
        if (ya < lo.y || yb > hi.y)
            continue;
        ib = (s_ >> 8) & 3;
        ia = (s_ & 0xc00) >> 10;
        float zb = t->v[ib]->z;
        float za = t->v[ia]->z;
        if (za < lo.z || zb > hi.z)
            continue;
        ScenePoint* p1 = (ScenePoint*)&t->v[1]->x;
        ScenePoint* p2 = (ScenePoint*)&t->v[2]->x;
        ScenePoint e1(*p1);
        e1 -= *(ScenePoint*)&a->x;
        ScenePoint e2(*p2);
        e2 -= *(ScenePoint*)&a->x;
        ScenePoint cp;
        float tmp[3];
        if (TriClosest4b(pos, &a->x, &e1.x, &e2.x, &cp.x) > rr)
            continue;
        if (n == 0) {
            if (b != 0) {
                b[0] = cp.x;
                b[1] = cp.y;
                b[2] = cp.z;
            }
            if (c != 0) {
                c[0] = t->nx;
                c[1] = t->ny;
                c[2] = t->nz;
            }
            if (surf != 0) {
                *surf = t->id;
            }
        }
        float* d = ((V3Diff*)pos)->Sub(tmp, &cp.x);
        s.x += d[0];
        s.y += d[1];
        s.z += d[2];
        n++;
    }
    if (n != 0) {
        double zv = s.z, yv = s.y;
        float len;
        double l = yv * yv;
        l += s.x * s.x;
        l += zv * zv;
        zv = sqrt(l);
        len = (float)zv;
        double k = DAT_004e1348 / len;
        float kf = (float)k;
        s.x = kf * s.x;
        s.y = s.y * k;
        s.z = s.z * k;
    }
    a_[0] = s.x;
    a_[1] = s.y;
    a_[2] = s.z;
    return n;
}


// FUNCTION: RALLYTROPHY 0x419be0
// 2026-12-05 (rung 10, exact): 738 -> 748 bytes, 577 -> 0 differing. Evidence: the original keeps EH state 1 in dl and jumps into the middle of `mov dl,1 / mov [state],dl` from the plane-test exit, so several exits restore state 1: a `for (; t; t = t->next)` loop with `continue` exits (577 -> 132, size exact, q bits move to ebx). Then `ScenePoint e1(*p1); e1 -= a;` / `ScenePoint e2(*p2);` copy-ctor form (132 -> 82: no early fld), `Sph419 P; P.c = pos; P.d = r;` after the zero stores and before `t = head; n = 0;` (82 -> 0). The volatile q store, the `pa` local and the do-while are gone. Rejected on the way: memcpy/POD block copies and pointer-helper copies of e1 (same code as operator=), Sph ctor variants with member-init lists (82), by-value ScenePoint ctor argument (761-784 bytes).
// Was: NONMATCHING, built 738 vs 748 bytes, 577 differing (history below).
// 2026-11-18 (iter 4): `Tri* t = head;` hoisted above `Sph419 P` (head load early, as original) and `ss.x = ss.y = ss.z = 0.0f` (emits the original's store order z,y,x): raw 73 -> 63, norm 49 -> 47, size 738. Failed: Sph419 ctor via ScenePoint copy-ctor (identical), dropping the volatile q store (norm 60), float qq[2]/spare float/char locals instead of it (58+), SubP by-value / SubQ return-value / `e1 = *p1; e1 -= *pa` (assignment, pre-declared) / copies-then-subs ordering (746 bytes but raw 85) / field-wise subs; POD P3 struct-assign copy of e1/e2 (all three int-copied as original, but scheduler interleaves the x fsub into the copy: raw 63 norm 49-59, 753 bytes).
// Pass 2026-11-13: 72 -> 50 insns differ (726 -> 730 bytes, orig 748): e1/e2 operands hoisted as ScenePoint* pa/p1/p2 before the copies (same form as Closest).
// reason: first draft; SEH/temp layout unchecked.
// Tried 2026-10-30 night: pos copy as Sph419 (ScenePoint+r, dtor) for EH state, ScenePoint -= for plane/edge vectors, forceinline sphere test, chained sx=sy=sz=0, rr hoisted (163->136); still differs: original frame is 4 bytes bigger, e1/e2 are int-copied before the fsub (ours fuses the z fld), sphere d2 temp lives in a dead param slot, EH state numbering ends 5/1 vs ours 4/0 (v4 gets 5 with extra ScenePoint tmp but scores 141).
// Tried 2026-11-04: ED+float s[3] -> `ScenePoint ss` as the real accumulator (state 0; ED was a guess): 73->72 insns, EH stores now 1/5/1 like the original (it keeps state value 1 in dl). Original EH objects: ss, P, then per candidate dv,e1,e2,cp.
// Tried 2026-11-01 re-pass: 136->77 insns. Frame/slots now match (0x60 frame): sums as float s[3] plus a dead volatile store to a local q (forces the 4 extra bytes; slot order s/rr/q), empty-dtor struct ED declared first for EH states 0/1..5, int ok for setle/test. Still differs: e1/e2 and dv are fused (fld z straight into fsub) where the original int-copies all three fields first (field-wise, int-routed, volatile-view copies all scored worse), dot-product term order of dv, b/c/surf reloaded from stack vs held in ebx, and the sqrt normalisation keeps values on the FPU in the original.
int TriCollector::ContactList(float r, float* pos, float* a_, float* b, float* c, int* surf)
{
    ScenePoint ss;
    float rr = r * r;
    ss.x = ss.y = ss.z = 0.0f;
    Sph419 P;
    P.c = *(ScenePoint*)pos;
    P.d = r;
    Tri* t = head;
    int n = 0;
    for (; t != 0; t = t->next) {
        float q = (r + t->r) * (r + t->r);
        float dx = P.c.x - t->cx, dy = P.c.y - t->cy, dz = P.c.z - t->cz;
        float d2 = dx * dx + dy * dy + dz * dz;
        int ok = *(int*)&d2 <= *(int*)&q;
        if (!ok)
            continue;
        ScenePoint dv(*(ScenePoint*)pos);
        TVert* a = t->v[0];
        dv -= *(ScenePoint*)&a->x;
        float dp = dv.z * t->nz;
        dp = dv.y * t->ny + dp;
        dp = dv.x * t->nx + dp;
        if (dp < DAT_004e134c)
            continue;
        ScenePoint* p1 = (ScenePoint*)&t->v[1]->x;
        ScenePoint* p2 = (ScenePoint*)&t->v[2]->x;
        ScenePoint e1(*p1);
        e1 -= *(ScenePoint*)&a->x;
        ScenePoint e2(*p2);
        e2 -= *(ScenePoint*)&a->x;
        ScenePoint cp;
        float tmp[3];
        if (TriClosest4b(pos, &a->x, &e1.x, &e2.x, &cp.x) > rr)
            continue;
        if (n == 0) {
            if (b != 0) {
                b[0] = cp.x;
                b[1] = cp.y;
                b[2] = cp.z;
            }
            if (c != 0) {
                c[0] = t->nx;
                c[1] = t->ny;
                c[2] = t->nz;
            }
            if (surf != 0) {
                *surf = t->id;
            }
        }
        float* d = ((V3Diff*)pos)->Sub(tmp, &cp.x);
        ss.x += d[0];
        ss.y += d[1];
        ss.z += d[2];
        n++;
    }
    if (n != 0) {
        double zv = ss.z, yv = ss.y;
        float len;
        double l = yv * yv + zv * zv;
        l = l + ss.x * ss.x;
        zv = sqrt(l);
        len = (float)zv;
        double k = DAT_004e1348 / len;
        float kf = (float)k;
        ss.x = kf * ss.x;
        ss.y = ss.y * k;
        ss.z = ss.z * k;
    }
    a_[0] = ss.x;
    a_[1] = ss.y;
    a_[2] = ss.z;
    return n;
}
