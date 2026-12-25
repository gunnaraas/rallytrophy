// Collision triangle tree and sphere-query collector (0x418570-0x419be0).
// Formerly src/unk_418760.cpp.
// 2026-12-14 (iteration 173): split off unk_418570.cpp: TriCollector/SweepQuery 0x418760..0x419be0 (segment 0x418751..0x419ef0).
#include "tri_collector.h"
#include "col_model.h"
#include "triangle_math.h"
#include <math.h>

Tri* g_walkTriangles;  // 0x508500
// 2026-12-15 (iteration 230): V3Diff retired (its Sub is Vec3::operator- 0x414330; Contact / ContactList now write `s += *(Vec3*)pos - cp;`, exact):
#if 0
struct V3Diff { float x, y, z; float* Sub(float* out, const float* o) const; }; // 0x414330
#endif

#define IN_BOX(t, s) \
    (!((t)->v[((s) >> 2) & 3]->position.x < mn[0]) && (t)->v[(s) & 3]->position.x <= mx[0] && \
     !((t)->v[((s) >> 6) & 3]->position.y < mn[1]) && (t)->v[((s) >> 4) & 3]->position.y <= mx[1] && \
     !((t)->v[((s) >> 10) & 3]->position.z < mn[2]) && (t)->v[((s) >> 8) & 3]->position.z <= mx[2])

// std::vector<Tri*> as Walk uses it: push_back expands VC6's insert(end(), 1, x) inline, with _Construct,
// _Ucopy, _Ufill, _Destroy and size() left as calls (0x403140, 0x424320, 0x424350, 0x403130, 0x414460).
// 2026-12-23 (iteration 324): HitVec retired, Walk uses the real push_back (same bytes, same calls). Previous lines: commit 56a4a7e1.

// FUNCTION: RALLYTROPHY 0x418760
void TriCollector::Walk(BoundsNode* n)
{
    while (n->min.x <= mx[0]) {
        if (!(n->min.y <= mx[1])) return;
        if (!(n->min.z <= mx[2])) return;
        if (n->max.x < mn[0]) return;
        if (n->max.y < mn[1]) return;
        if (n->max.z < mn[2]) return;
        if (n->left == 0) {
            if (n->count > 0) {
                short* ip = n->indices;
                int c = n->count;
                do {
                    int k = *ip;
                    if (g_walkTriangles[k].surfaceId < limit) {
                        Tri* t = &g_walkTriangles[k];
                        int s = t->sel;
                        if (IN_BOX(t, s))
                            { Tri* hit = t; hits.push_back(hit); }
                    }
                    ip++;
                } while (--c != 0);
            }
            return;
        }
        Walk(n->left);
        n = n->right;
    }
}

// FUNCTION: RALLYTROPHY 0x418a70
// reason: first draft; unchecked against original
void TriCollector::Gather(ColModel* m)
{
    BoundsNode* root = m->root;
    if (root != 0) {
        g_walkTriangles = m->tris;
        Walk(root->left);
        Walk(root->right);
        return;
    }
    Tri* t = m->tris;
    int c = m->nTris;
    for (; c != 0; c--) {
        if (t->surfaceId < limit && Overlaps(t, 0) && Overlaps(t, 2) && Overlaps(t, 1)) {
            // 2026-12-19 (iteration 275): TriVector::Insert (previous line `InsN(hits.end(), 1, &t);`: commit 495f1c4).
            // 2026-12-23 (iteration 324): the real push_back; the box test is TriCollector::Overlaps per axis (was IN_BOX_XZY). Its inline cost leaves
            // the fill insert (469 nodes) out of the budget, so 0x4bc680 is called as in the original. Previous lines: commit 56a4a7e1.
            hits.push_back(t);
        }
        t++;
    }
}

#include <string>
#include <math.h>
#include "sweep_query.h"
#include "tri_collector.h"


// 2026-12-19 (iteration 272): Cast's dead sweep sphere is the real SceneSphere (centre + radius, scene_object.h) and its state-7
// placeholder a ScenePoint as in Closest; the two file-local stand-ins are unused. Old lines:
#if 0
struct SphY { Vec3 c; float d; ~SphY() {} };
struct EmptyD { ~EmptyD() {} };
#endif
// 2026-12-24 (iteration 343): SphX is retired (nothing uses it). Previous lines: commit 8124cf5a.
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
// History: analysis/history/tri_collector.md
float TriCollector::Cast(float r, Vec3* org, Vec3* dir, Vec3* outPt, Vec3* outN)
{
    float d2 = dir->x * dir->x + dir->y * dir->y + dir->z * dir->z;
    if (d2 == 0.0f)
        return Closest(r, org, outPt, outN);
// 2026-12-19 (iteration 276): e and dv declared together as the exact sibling Closest 0x4193a0 declares lo / hi (previous lines
// `ScenePoint e;` and `ScenePoint dv = *(ScenePoint*)dir;`: commit bed2c18): the state-0 store comes first, as in the original.
    Vec3 e, dv;
    SceneSphere sph; // 2026-12-22 (iteration 307): declared with e / dv (its EH state marker is a scheduling barrier)
    e = *org;
    e += *dir;
    dv = *dir;
    Vec3 sm;
    sm = *org;
    sm.x += e.x; sm.y += e.y; sm.z += e.z;
    sm.x *= 0.5f; sm.y *= 0.5f; sm.z *= 0.5f;
    sph.center = sm; sph.radius = (float)sqrt(d2) * 0.5f + r;
    Tri* first = 0;
    Tri* last = 0;
    Vec3 mn, mx;
    mn = *org;
    mx = *org;
    if (e.x < mn.x) mn.x = e.x; else if (e.x > mx.x) mx.x = e.x;
    if (e.y < mn.y) mn.y = e.y; else if (e.y > mx.y) mx.y = e.y;
    if (e.z < mn.z) mn.z = e.z; else if (e.z > mx.z) mx.z = e.z;
    mn.x -= r; mn.y -= r; mn.z -= r;
    mx.x += r; mx.y += r; mx.z += r;
    unsigned i = 0;
    Tri** it = hits.begin();
    for (; i < hits.size(); i++, it++) {
        Tri* t = *it;
        Vec3& n = t->n; // 2026-12-22 (iteration 307): named as in the second loop (was t->n.x / .y / .z: commit 75f23497)
        if (dv.x * n.x + dv.y * n.y + dv.z * n.z >= -1e-5f)
            continue;
        unsigned s = t->sel;
        if (t->v[(s >> 6) & 3]->position.y < mn.y || t->v[(s >> 4) & 3]->position.y > mx.y)
            continue;
        if (t->v[(s >> 2) & 3]->position.x < mn.x || t->v[s & 3]->position.x > mx.x)
            continue;
        if (t->v[(s >> 10) & 3]->position.z < mn.z || t->v[(s >> 8) & 3]->position.z > mx.z)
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
    Vec3 hitPtV;
    Vec3 p; // unreferenced (EH state 7, ebp-0xc in the original), declared as Closest 0x4193a0 declares its state-4 local
    for (; first != 0; first = first->next) {
        Vec3& n = first->n;
        float den = n.z * dir->z;
        den = n.y * dir->y + den;
        den = n.x * dir->x + den;
        float num = n.y * org->y;
        num = n.z * org->z + num;
        num = n.x * org->x + num;
        num = first->d - num;
        float tt = (num + r) / den;
        if (tt < 0.0f || tt >= bestT)
            continue;
        TVert* a = first->v[0];
        TVert* b = first->v[1];
        TVert* c = first->v[2];
        const Vec3* pa = &a->position;
        const Vec3* pb = &b->position;
        const Vec3* pc = &c->position;
        Vec3 e1(*pb);
        e1 -= *pa;
        Vec3 e2(*pc);
        e2 -= *pa;
        Vec3 e3(*pc);
        e3 -= *pb;
        Vec3 q(*org);
        q += *dir * tt;
        q -= n * r;
        if (PointInTriangle(&q, &n, pa, pb, pc)) {
            bestT = tt;
            bestTri = first;
            edge = 0;
            hitPtV.x = q.x; hitPtV.y = q.y; hitPtV.z = q.z;
            continue; // 2026-12-22 (iteration 307): was an else around the edge sweeps (previous lines: commit 75f23497); see above
        }
        if (*first->e[0] == 0) {
            *first->e[0] = 1;
            if (SweepSphereEdge(org, dir, r, pa, pb, &bestT, &hitPtV)) { bestTri = first; edge = 1; }
        }
        if (*first->e[1] == 0) {
            *first->e[1] = 1;
            if (SweepSphereEdge(org, dir, r, pb, pc, &bestT, &hitPtV)) { bestTri = first; edge = 2; }
        }
        if (*first->e[2] == 0) {
            *first->e[2] = 1;
            if (SweepSphereEdge(org, dir, r, pc, pa, &bestT, &hitPtV)) { bestTri = first; edge = 3; }
        }
    }

    if (outPt != 0) {
        outPt->x = hitPtV.x; outPt->y = hitPtV.y; outPt->z = hitPtV.z;
        if (outN != 0) {
            if (edge == -1) {
                outN->x = 0.0f; outN->y = 0.0f; outN->z = 0.0f;
            } else if (edge == 0) {
                outN->x = bestTri->n.x; outN->y = bestTri->n.y; outN->z = bestTri->n.z;
            } else {
                Vec3 e = *org + *dir * bestT;
                float vx = e.x - outPt->x, vy = e.y - outPt->y, vz = e.z - outPt->z;
                // 2026-12-22 (iteration 307): the reciprocal is no named local (was `float inv = ...`: commit 75f23497), so it sorts after vx / vy / vz.
                outN->x = vx * RecipLength(vx, vy, vz);
                outN->y = vy * RecipLength(vx, vy, vz);
                outN->z = vz * RecipLength(vx, vy, vz);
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
        if (t->v[(s >> 6) & 3]->position.y < mn.y || t->v[(s >> 4) & 3]->position.y > mx.y)
            continue;
        if (t->v[(s >> 2) & 3]->position.x < mn.x || t->v[s & 3]->position.x > mx.x)
            continue;
        if (t->v[(s >> 10) & 3]->position.z < mn.z || t->v[(s >> 8) & 3]->position.z > mx.z)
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
        const Vec3* pa = &a->position;
        const Vec3* pb = &b->position;
        const Vec3* pc = &c->position;
        Vec3 e1(*pb);
        e1 -= *pa;
        Vec3 e2(*pc);
        e2 -= *pa;
        Vec3 e3(*pc);
        e3 -= *pb;
        ScenePoint q(*(ScenePoint*)org);
        q += *(ScenePoint*)dir * tt;
        q -= n * r;
        if (PointInTriangle(&q, &n, pa, pb, pc)) {
            bestT = tt;
            bestTri = first;
            edge = 0;
            hitPtV.x = q.x; hitPtV.y = q.y; hitPtV.z = q.z;
        } else {
            if (*first->e[0] == 0) {
                *first->e[0] = 1;
                if (SweepSphereEdge((const Vec3*)org, (const Vec3*)dir, r, pa, pb, &bestT, &hitPtV)) { bestTri = first; edge = 1; }
            }
            if (*first->e[1] == 0) {
                *first->e[1] = 1;
                if (SweepSphereEdge((const Vec3*)org, (const Vec3*)dir, r, pb, pc, &bestT, &hitPtV)) { bestTri = first; edge = 2; }
            }
            if (*first->e[2] == 0) {
                *first->e[2] = 1;
                if (SweepSphereEdge((const Vec3*)org, (const Vec3*)dir, r, pc, pa, &bestT, &hitPtV)) { bestTri = first; edge = 3; }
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
// 2026-12-25 (iteration 350): Sph419 (the sphere P below) was the SceneSphere. Previous lines: commit 136fa465.

// 2026-12-15 (iteration 219): ehcheck: the original's state-4 object is at ebp-0xc, the built `unused` at ebp-0x28 (res/unused swapped: res -0x4c, unused -0x28; an empty-class stand-in: -0x20). Not found; left.
// 2026-12-15 (iteration 231, rung 0b): the state-4 local is unreferenced, so VC6 gives it a slot by symbol-table order, which depends on its NAME (bytes unchanged for every name): unused/tmp/c -0x28, a/best -0x20, zz/hitPt -0x48, n/normal -0x50, nrmV/pt/point -0x4c, closest/nearest -0x54, v -0x34, hitPos -0x44; `p` and `hit3` give -0xc (the original's slot, the top of the frame). Renamed `p` (ehcheck identical). The block-scoped form `{ ScenePoint unused; for ... }` gave -0x7c, `const ScenePoint& unused = ScenePoint()` -0x50, 4-byte / empty / int z[] classes -0x20, Sph419 -0x2c.
// FUNCTION: RALLYTROPHY 0x4193a0
// Loops use `continue` exits and declare-then-assign copies (Sph419 P; P.c = pos; P.d = r; ScenePoint lo, hi).
// Hit loop builds e1 by copy-ctor with pa/p1/p2 pointers up front; loop 2 walks headT itself; res copied last.
// ScenePoint res replaces float cp[3] and an unused ScenePoint supplies EH state 4.
// History: analysis/history/unk_418570.md
float TriCollector::Closest(float r, Vec3* pos, Vec3* out, Vec3* nrm)
{
    float rr = r * r;
    SceneSphere P;
    P.center = *pos;
    P.radius = r;
    Vec3 lo, hi;
    lo = *pos;
    hi = *pos;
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
        float q = (r + t->circle.radius) * (r + t->circle.radius);
        float dx = P.center.x - t->circle.center.x, dy = P.center.y - t->circle.center.y, dz = P.center.z - t->circle.center.z;
        float d2 = dx * dx + dy * dy + dz * dz;
        if (*(int*)&d2 > *(int*)&q)
            continue;
        unsigned s = t->sel;
        if (t->v[(s >> 2) & 3]->position.x < lo.x || t->v[s & 3]->position.x > hi.x)
            continue;
        if (t->v[(s >> 6) & 3]->position.y < lo.y || t->v[(s >> 4) & 3]->position.y > hi.y)
            continue;
        if (t->v[(s >> 10) & 3]->position.z < lo.z || t->v[(s >> 8) & 3]->position.z > hi.z)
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
    Vec3 res;
#if 0 // 2026-12-15 (iteration 231): renamed, see the next line
    ScenePoint unused; // fakematch: the original unwind map has a storage-less destructible local here (EH state 4)
#endif
    Vec3 p; // (tag removed 2026-12-24, iteration 344: the original's unwind table shows this object, so it is evidence and not steering) 2026-12-15 (iteration 231) unreferenced local (EH state 4); its frame slot follows the name (symbol-table order): `p` gives ebp-0xc as the original
    for (; headT != 0; headT = headT->next) { // walks the list variable itself, as the original (one register)
        Vec3* pa = &headT->v[0]->position;
        Vec3* p1 = &headT->v[1]->position;
        Vec3* p2 = &headT->v[2]->position;
        Vec3 e1(*p1);
        e1 -= *pa;
        Vec3 e2(*p2);
        e2 -= *pa;
        Vec3 cp;
        if (TriClosest4b(&pos->x, &pa->x, &e1.x, &e2.x, &cp.x) <= rr) {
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
                out->x = res.x;
                out->y = res.y;
                out->z = res.z;
            }
        } else {
            out->x = 0.0f;
            out->y = 0.0f;
            out->z = 0.0f;
        }
        if (nrm != 0) {
            if (hit == 0) {
                nrm->x = found->n.x;
                nrm->y = found->n.y;
                nrm->z = found->n.z;
            } else {
                nrm->x = 0.0f;
                nrm->y = 0.0f;
                nrm->z = 0.0f;
            }
        }
    }
    return ret;
}

// FUNCTION: RALLYTROPHY 0x419770
// Use `if (...) continue;` exits, not nested ifs (each exit is an EH-state restore, which changes register weights).
// Copy-construct dv/e1/e2 at first use; `Sph419 P; P.c = pos; P.d = r;`; lo/hi stay declare-then-assign.
// History: analysis/history/unk_418570.md
int TriCollector::Contact(float r, Vec3* pos, Vec3* direction, Vec3* point, Vec3* normal, int* surf)
{
    Vec3 s;
    float rr = r * r;
    s.x = s.y = s.z = 0.0f;
    SceneSphere P;
    P.center = *pos;
    P.radius = r;
    Vec3 lo, hi;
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
        float q = (r + t->circle.radius) * (r + t->circle.radius);
        float dx = P.center.x - t->circle.center.x, dy = P.center.y - t->circle.center.y, dz = P.center.z - t->circle.center.z;
        float d2 = dy * dy;
        d2 += dz * dz;
        d2 += dx * dx;
        int ok = *(int*)&d2 <= *(int*)&q;
        if (!ok)
            continue;
        Vec3 dv(*pos);
        TVert* a = t->v[0];
        dv -= a->position;
        float dp = dv.z * t->n.z;
        dp = dv.y * t->n.y + dp;
        dp = dv.x * t->n.x + dp;
        if (dp < 0.0f)
            continue;
        unsigned s_ = t->sel;
        unsigned ib = s_ & 3, ia = (s_ >> 2) & 3;
        float xb = t->v[ib]->position.x;
        float xa = t->v[ia]->position.x;
        if (xa < lo.x || xb > hi.x)
            continue;
        ib = (s_ >> 4) & 3;
        ia = (s_ >> 6) & 3;
        float yb = t->v[ib]->position.y;
        float ya = t->v[ia]->position.y;
        if (ya < lo.y || yb > hi.y)
            continue;
        ib = (s_ >> 8) & 3;
        ia = (s_ & 0xc00) >> 10;
        float zb = t->v[ib]->position.z;
        float za = t->v[ia]->position.z;
        if (za < lo.z || zb > hi.z)
            continue;
        Vec3* p1 = &t->v[1]->position;
        Vec3* p2 = &t->v[2]->position;
        Vec3 e1(*p1);
        e1 -= a->position;
        Vec3 e2(*p2);
        e2 -= a->position;
        Vec3 cp;
        if (TriClosest4b(&pos->x, &a->position.x, &e1.x, &e2.x, &cp.x) > rr)
            continue;
        if (n == 0) {
            if (point != 0) {
                point->x = cp.x;
                point->y = cp.y;
                point->z = cp.z;
            }
            if (normal != 0) {
                normal->x = t->n.x;
                normal->y = t->n.y;
                normal->z = t->n.z;
            }
            if (surf != 0) {
                *surf = t->surfaceId;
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
        double k = 1.0f / len;
        float kf = (float)k;
        s.x = kf * s.x;
        s.y = s.y * k;
        s.z = s.z * k;
    }
    direction->x = s.x;
    direction->y = s.y;
    direction->z = s.z;
    return n;
}


// FUNCTION: RALLYTROPHY 0x419be0
// A `for (; t; t = t->next)` loop with `continue` exits keeps EH state 1 in dl; e1/e2 use the copy-ctor form.
// Sph419 P is set up after the zero stores and before `t = head; n = 0;`; no volatile q store, no do-while.
// History: analysis/history/unk_418570.md
int TriCollector::ContactList(float r, Vec3* pos, Vec3* direction, Vec3* point, Vec3* normal, int* surf)
{
    Vec3 ss;
    float rr = r * r;
    ss.x = ss.y = ss.z = 0.0f;
    SceneSphere P;
    P.center = *pos;
    P.radius = r;
    Tri* t = head;
    int n = 0;
    for (; t != 0; t = t->next) {
        float q = (r + t->circle.radius) * (r + t->circle.radius);
        float dx = P.center.x - t->circle.center.x, dy = P.center.y - t->circle.center.y, dz = P.center.z - t->circle.center.z;
        float d2 = dx * dx + dy * dy + dz * dz;
        int ok = *(int*)&d2 <= *(int*)&q;
        if (!ok)
            continue;
        Vec3 dv(*pos);
        TVert* a = t->v[0];
        dv -= a->position;
        float dp = dv.z * t->n.z;
        dp = dv.y * t->n.y + dp;
        dp = dv.x * t->n.x + dp;
        if (dp < 0.0f)
            continue;
        Vec3* p1 = &t->v[1]->position;
        Vec3* p2 = &t->v[2]->position;
        Vec3 e1(*p1);
        e1 -= a->position;
        Vec3 e2(*p2);
        e2 -= a->position;
        Vec3 cp;
        if (TriClosest4b(&pos->x, &a->position.x, &e1.x, &e2.x, &cp.x) > rr)
            continue;
        if (n == 0) {
            if (point != 0) {
                point->x = cp.x;
                point->y = cp.y;
                point->z = cp.z;
            }
            if (normal != 0) {
                normal->x = t->n.x;
                normal->y = t->n.y;
                normal->z = t->n.z;
            }
            if (surf != 0) {
                *surf = t->surfaceId;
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
        double k = 1.0f / len;
        float kf = (float)k;
        ss.x = kf * ss.x;
        ss.y = ss.y * k;
        ss.z = ss.z * k;
    }
    direction->x = ss.x;
    direction->y = ss.y;
    direction->z = ss.z;
    return n;
}

// 2026-12-23 (iteration 324): the out-of-line TriVector members (Erase, Reserve) that stood here are retired with the class. Previous lines: commit 56a4a7e1.
