// Collision triangle tree and sphere-query collector (0x418570-0x419be0).
// 2026-12-14 (iteration 173): split off unk_418570.cpp: TriCollector/SweepQuery 0x418760..0x419be0 (segment 0x418751..0x419ef0).
#include "unk_418570.h"
#include <math.h>

extern "C" void* fun_004c1276(int bytes);
extern "C" void fun_004bd000(void* p);
extern "C" float fun_004b3800(float* p, float* org, float* e1, float* e2, float* out); // closest point on triangle, returns dist^2
float TriClosest4b(float* p, float* org, float* e1, float* e2, float* out); // C++ linkage: may throw, unlike the extern "C" original name
#pragma comment(linker, "/alternatename:?TriClosest4b@@YAMPAM0000@Z=_fun_004b3800")
#pragma comment(linker, "/alternatename:?SweepSphereEdge@@YADPAM0M0000@Z=_fun_004b4090")
extern float DAT_004e134c, DAT_004e1348;
extern Tri* DAT_00508500;
struct V3p { float x, y, z; };
// 2026-12-15 (iteration 230): V3Diff retired (its Sub is Vec3::operator- 0x414330; Contact / ContactList now write `s += *(Vec3*)pos - cp;`, exact):
#if 0
struct V3Diff { float x, y, z; float* Sub(float* out, const float* o) const; }; // 0x414330
#endif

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
            // 2026-12-19 (iteration 275): TriVector::Insert (previous line `InsN(hits.end(), 1, &t);`: commit 495f1c4).
            hits.Insert(hits.end(), 1, t);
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
char __cdecl SweepSphereEdge(float* org, float* dir, float r, float* a, float* b, float* t, float* hit); // sphere vs edge

// 2026-12-19 (iteration 272): Cast's dead sweep sphere is the real SceneSphere (centre + radius, scene_object.h) and its state-7
// placeholder a ScenePoint as in Closest; the two file-local stand-ins are unused. Old lines:
#if 0
struct SphY { Vec3 c; float d; ~SphY() {} };
struct EmptyD { ~EmptyD() {} };
#endif
struct SphX { Vec3 c; float d; SphX(const Vec3& p, float r) : c(p) { d = r; } ~SphX() {} };
// 1 / length of (x, y, z).
// fakematch: 2026-12-22 (iteration 307) one-site helper called at each of the three uses in TriCollector::Cast; a named reciprocal sorts before vx / vy / vz.
// The compiler shares the value, one sqrt is computed.
static __forceinline float RecipLength(float x, float y, float z)
{
    return 1.0f / (float)sqrt(z * z + y * y + x * x);
}

// FUNCTION: RALLYTROPHY 0x418b90
// 2026-12-22 (iteration 307): EXACT (922 -> 0). Read from traces (reference weights of hook 10725b42), each step tested:
// - `continue` after the face hit instead of an else around the edge sweeps (922 -> 33, size 2054): the zero constant's web weighed 2 and had
//   only edi left, so outPt avoided edi (cost 100 * 2) and edge took it. With the continue its weight no longer counts against edi.
// - sph declared with e / dv, sm declared then assigned (33 -> 24, then the last 9 bytes): schedule of the sum.
// - `ScenePoint& n` in loop 1 as in loop 2: one more named local moves loop 2's n to a number whose sort key is above org's (n.x first).
// - RecipLength written at each use instead of a named inv: the shared value sorts after vx / vy / vz, which also gives the vz / inv slots.
// Previous lines: commit 75f23497.
// History: analysis/history/unk_418760.md
float TriCollector::Cast(float r, float* org, float* dir, float* outPt, float* outN)
{
    float d2 = dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2];
    if (d2 == DAT_004e134c)
        return Closest(r, org, outPt, outN);
// 2026-12-19 (iteration 276): e and dv declared together as the exact sibling Closest 0x4193a0 declares lo / hi (previous lines
// `ScenePoint e;` and `ScenePoint dv = *(ScenePoint*)dir;`: commit bed2c18): the state-0 store comes first, as in the original.
    ScenePoint e, dv;
    SceneSphere sph; // 2026-12-22 (iteration 307): declared with e / dv (its EH state marker is a scheduling barrier)
    e = *(ScenePoint*)org;
    e += *(ScenePoint*)dir;
    dv = *(ScenePoint*)dir;
    ScenePoint sm;
    sm = *(ScenePoint*)org;
    sm.x += e.x; sm.y += e.y; sm.z += e.z;
    sm.x *= 0.5f; sm.y *= 0.5f; sm.z *= 0.5f;
    sph.center = sm; sph.radius = (float)sqrt(d2) * 0.5f + r;
    Tri* first = 0;
    Tri* last = 0;
    ScenePoint mn, mx;
    mn = *(ScenePoint*)org;
    mx = *(ScenePoint*)org;
    if (e.x < mn.x) mn.x = e.x; else if (e.x > mx.x) mx.x = e.x;
    if (e.y < mn.y) mn.y = e.y; else if (e.y > mx.y) mx.y = e.y;
    if (e.z < mn.z) mn.z = e.z; else if (e.z > mx.z) mx.z = e.z;
    mn.x -= r; mn.y -= r; mn.z -= r;
    mx.x += r; mx.y += r; mx.z += r;
    unsigned i = 0;
    Tri** it = hits.begin();
    for (; i < hits.size(); i++, it++) {
        Tri* t = *it;
        ScenePoint& n = t->n; // 2026-12-22 (iteration 307): named as in the second loop (was t->n.x / .y / .z: commit 75f23497)
        if (dv.x * n.x + dv.y * n.y + dv.z * n.z >= DAT_004e1408)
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
    Tri* bestTri = 0;
    ScenePoint hitPtV;
    ScenePoint p; // unreferenced (EH state 7, ebp-0xc in the original), declared as Closest 0x4193a0 declares its state-4 local
    for (; first != 0; first = first->next) {
        ScenePoint& n = first->n;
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
        TVert* a = first->v[0];
        TVert* b = first->v[1];
        TVert* c = first->v[2];
        float* pa = &a->x;
        float* pb = &b->x;
        float* pc = &c->x;
        Vec3 e1(*(Vec3*)pb);
        e1 -= *(Vec3*)pa;
        Vec3 e2(*(Vec3*)pc);
        e2 -= *(Vec3*)pa;
        Vec3 e3(*(Vec3*)pc);
        e3 -= *(Vec3*)pb;
        ScenePoint q(*(ScenePoint*)org);
        q += *(ScenePoint*)dir * tt;
        q -= n * r;
        if (fun_004b3ee0(&q.x, &n.x, pa, pb, pc)) {
            bestT = tt;
            bestTri = first;
            edge = 0;
            hitPtV.x = q.x; hitPtV.y = q.y; hitPtV.z = q.z;
            continue; // 2026-12-22 (iteration 307): was an else around the edge sweeps (previous lines: commit 75f23497); see above
        }
        if (*first->e[0] == 0) {
            *first->e[0] = 1;
            if (SweepSphereEdge(org, dir, r, pa, pb, &bestT, &hitPtV.x)) { bestTri = first; edge = 1; }
        }
        if (*first->e[1] == 0) {
            *first->e[1] = 1;
            if (SweepSphereEdge(org, dir, r, pb, pc, &bestT, &hitPtV.x)) { bestTri = first; edge = 2; }
        }
        if (*first->e[2] == 0) {
            *first->e[2] = 1;
            if (SweepSphereEdge(org, dir, r, pc, pa, &bestT, &hitPtV.x)) { bestTri = first; edge = 3; }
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
                ScenePoint e = *(ScenePoint*)org + *(ScenePoint*)dir * bestT;
                float vx = e.x - outPt[0], vy = e.y - outPt[1], vz = e.z - outPt[2];
                // 2026-12-22 (iteration 307): the reciprocal is no named local (was `float inv = ...`: commit 75f23497), so it sorts after vx / vy / vz.
                outN[0] = vx * RecipLength(vx, vy, vz);
                outN[1] = vy * RecipLength(vx, vy, vz);
                outN[2] = vz * RecipLength(vx, vy, vz);
            }
        }
    }
    return bestT;
}
#if 0 // 2026-12-19 (iteration 272): TriCollector::Cast body as of commit 3ac94a9 (replaced lines: e / sm / mn / mx / sph,
      // the loop-1 cursor p, the EmptyD placeholder, the n cast and the c / a / b order). Old body:
    float d2 = dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2];
    if (d2 == DAT_004e134c)
        return Closest(r, org, outPt, outN);
    ScenePoint e = *(ScenePoint*)org; e += *(ScenePoint*)dir;
    ScenePoint dv = *(ScenePoint*)dir;
    SphY sph;
    Vec3 sm; sm.x = org[0]; sm.x += e.x; sm.y = org[1]; sm.z = org[2]; sm.y += e.y; sm.z += e.z;
    sm.x *= 0.5f; sm.y *= 0.5f; sm.z *= 0.5f;
    sph.c = sm; sph.d = (float)sqrt(d2) * 0.5f + r; // sm/sph keep Vec3: a ScenePoint sph.c adds an EH state (2050 bytes, 1626 differing)
    Tri* first = 0;
    Tri* last = 0;
    Vec3 mn, mx; mn.x = org[0]; mn.y = org[1]; mn.z = org[2]; mx.x = org[0]; mx.y = org[1]; mx.z = org[2];
    Tri** p = hits.begin();
    if (e.x < mn.x) mn.x = e.x; else if (e.x > mx.x) mx.x = e.x;
    if (e.y < mn.y) mn.y = e.y; else if (e.y > mx.y) mx.y = e.y;
    if (e.z < mn.z) mn.z = e.z; else if (e.z > mx.z) mx.z = e.z;
    mn.x -= r; mn.y -= r; mn.z -= r;
    mx.x += r; mx.y += r; mx.z += r;
    unsigned i = 0;
    for (; i < hits.size(); i++, p++) {
        Tri* t = *p;
        if (dv.x * t->n.x + dv.y * t->n.y + dv.z * t->n.z >= DAT_004e1408)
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
    Tri* bestTri = 0;
    ScenePoint hitPtV;
    EmptyD z7;
    for (; first != 0; first = first->next) {
        ScenePoint& n = *(ScenePoint*)&first->n; // the decomp keeps two vector classes (CTri stores Vec3)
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
        ScenePoint q(*(ScenePoint*)org);
        q += *(ScenePoint*)dir * tt;
        q -= n * r;
        if (fun_004b3ee0(&q.x, &n.x, pa, pb, pc)) {
            bestT = tt;
            bestTri = first;
            edge = 0;
            hitPtV.x = q.x; hitPtV.y = q.y; hitPtV.z = q.z;
        } else {
            if (*first->e[0] == 0) {
                *first->e[0] = 1;
                if (SweepSphereEdge(org, dir, r, pa, pb, &bestT, &hitPtV.x)) { bestTri = first; edge = 1; }
            }
            if (*first->e[1] == 0) {
                *first->e[1] = 1;
                if (SweepSphereEdge(org, dir, r, pb, pc, &bestT, &hitPtV.x)) { bestTri = first; edge = 2; }
            }
            if (*first->e[2] == 0) {
                *first->e[2] = 1;
                if (SweepSphereEdge(org, dir, r, pc, pa, &bestT, &hitPtV.x)) { bestTri = first; edge = 3; }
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
                ScenePoint e = *(ScenePoint*)org + *(ScenePoint*)dir * bestT;
                float vx = e.x - outPt[0], vy = e.y - outPt[1], vz = e.z - outPt[2];
                float inv = DAT_004e1348 / (float)sqrt(vz * vz + vy * vy + vx * vx);
                outN[0] = vx * inv; outN[1] = vy * inv; outN[2] = vz * inv;
            }
        }
    }
    return bestT;
#endif

// Query sphere: centre and radius, filled in after construction (declare-then-assign gives the original store order).
struct Sph419 { ScenePoint c; float d; Sph419() {} ~Sph419() {} };

// 2026-12-15 (iteration 219): ehcheck: the original's state-4 object is at ebp-0xc, the built `unused` at ebp-0x28 (res/unused swapped: res -0x4c, unused -0x28; an empty-class stand-in: -0x20). Not found; left.
// 2026-12-15 (iteration 231, rung 0b): the state-4 local is unreferenced, so VC6 gives it a slot by symbol-table order, which depends on its NAME (bytes unchanged for every name): unused/tmp/c -0x28, a/best -0x20, zz/hitPt -0x48, n/normal -0x50, nrmV/pt/point -0x4c, closest/nearest -0x54, v -0x34, hitPos -0x44; `p` and `hit3` give -0xc (the original's slot, the top of the frame). Renamed `p` (ehcheck identical). The block-scoped form `{ ScenePoint unused; for ... }` gave -0x7c, `const ScenePoint& unused = ScenePoint()` -0x50, 4-byte / empty / int z[] classes -0x20, Sph419 -0x2c.
// FUNCTION: RALLYTROPHY 0x4193a0
// Loops use `continue` exits and declare-then-assign copies (Sph419 P; P.c = pos; P.d = r; ScenePoint lo, hi).
// Hit loop builds e1 by copy-ctor with pa/p1/p2 pointers up front; loop 2 walks headT itself; res copied last.
// ScenePoint res replaces float cp[3] and an unused ScenePoint supplies EH state 4.
// History: analysis/history/unk_418570.md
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
        float dx = P.c.x - t->c[0], dy = P.c.y - t->c[1], dz = P.c.z - t->c[2];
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
#if 0 // 2026-12-15 (iteration 231): renamed, see the next line
    ScenePoint unused; // fakematch: the original unwind map has a storage-less destructible local here (EH state 4)
#endif
    ScenePoint p; // fakematch: 2026-12-15 (iteration 231) unreferenced local (EH state 4); its frame slot follows the name (symbol-table order): `p` gives ebp-0xc as the original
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
                nrm[0] = found->n.x;
                nrm[1] = found->n.y;
                nrm[2] = found->n.z;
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
// Use `if (...) continue;` exits, not nested ifs (each exit is an EH-state restore, which changes register weights).
// Copy-construct dv/e1/e2 at first use; `Sph419 P; P.c = pos; P.d = r;`; lo/hi stay declare-then-assign.
// History: analysis/history/unk_418570.md
int TriCollector::Contact(float r, Vec3* pos, float* a_, float* b, float* c, int* surf)
{
    ScenePoint s;
    float rr = r * r;
    s.x = s.y = s.z = 0.0f;
    Sph419 P;
    P.c = *pos;
    P.d = r;
    ScenePoint lo, hi;
    lo = *pos;
    hi = *pos;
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
        float dx = P.c.x - t->c[0], dy = P.c.y - t->c[1], dz = P.c.z - t->c[2];
        float d2 = dy * dy;
        d2 += dz * dz;
        d2 += dx * dx;
        int ok = *(int*)&d2 <= *(int*)&q;
        if (!ok)
            continue;
        ScenePoint dv(*pos);
        TVert* a = t->v[0];
        dv -= *(ScenePoint*)&a->x;
        float dp = dv.z * t->n.z;
        dp = dv.y * t->n.y + dp;
        dp = dv.x * t->n.x + dp;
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
        if (TriClosest4b(&pos->x, &a->x, &e1.x, &e2.x, &cp.x) > rr)
            continue;
        if (n == 0) {
            if (b != 0) {
                b[0] = cp.x;
                b[1] = cp.y;
                b[2] = cp.z;
            }
            if (c != 0) {
                c[0] = t->n.x;
                c[1] = t->n.y;
                c[2] = t->n.z;
            }
            if (surf != 0) {
                *surf = t->id;
            }
        }
        s += *pos - cp;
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
// A `for (; t; t = t->next)` loop with `continue` exits keeps EH state 1 in dl; e1/e2 use the copy-ctor form.
// Sph419 P is set up after the zero stores and before `t = head; n = 0;`; no volatile q store, no do-while.
// History: analysis/history/unk_418570.md
int TriCollector::ContactList(float r, Vec3* pos, float* a_, float* b, float* c, int* surf)
{
    ScenePoint ss;
    float rr = r * r;
    ss.x = ss.y = ss.z = 0.0f;
    Sph419 P;
    P.c = *pos;
    P.d = r;
    Tri* t = head;
    int n = 0;
    for (; t != 0; t = t->next) {
        float q = (r + t->r) * (r + t->r);
        float dx = P.c.x - t->c[0], dy = P.c.y - t->c[1], dz = P.c.z - t->c[2];
        float d2 = dx * dx + dy * dy + dz * dz;
        int ok = *(int*)&d2 <= *(int*)&q;
        if (!ok)
            continue;
        ScenePoint dv(*pos);
        TVert* a = t->v[0];
        dv -= *(ScenePoint*)&a->x;
        float dp = dv.z * t->n.z;
        dp = dv.y * t->n.y + dp;
        dp = dv.x * t->n.x + dp;
        if (dp < DAT_004e134c)
            continue;
        ScenePoint* p1 = (ScenePoint*)&t->v[1]->x;
        ScenePoint* p2 = (ScenePoint*)&t->v[2]->x;
        ScenePoint e1(*p1);
        e1 -= *(ScenePoint*)&a->x;
        ScenePoint e2(*p2);
        e2 -= *(ScenePoint*)&a->x;
        ScenePoint cp;
        if (TriClosest4b(&pos->x, &a->x, &e1.x, &e2.x, &cp.x) > rr)
            continue;
        if (n == 0) {
            if (b != 0) {
                b[0] = cp.x;
                b[1] = cp.y;
                b[2] = cp.z;
            }
            if (c != 0) {
                c[0] = t->n.x;
                c[1] = t->n.y;
                c[2] = t->n.z;
            }
            if (surf != 0) {
                *surf = t->id;
            }
        }
        ss += *pos - cp;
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

// 2026-12-15 (iteration 233): the out-of-line vector members TriCollector's users call (Car::vec1430 / vec1464, ViewManager::buffer).
#pragma auto_inline(off)
TriVector::iterator TriVector::Erase(iterator first, iterator last) { return erase(first, last); }
void TriVector::Reserve(unsigned int n) { reserve(n); }
#pragma auto_inline(on)
