// Collision triangle tree and sphere-query collector (0x418570-0x419be0).
// TriCollector 0x418760..0x419be0 (segment 0x418751..0x419ef0).
#include "tri_collector.h"
#include "col_model.h"
#include "triangle_math.h"
#include <math.h>

Tri* g_walkTriangles;  // 0x508500

#define IN_BOX(t, s) \
    (!((t)->v[((s) >> 2) & 3]->position.x < mn[0]) && (t)->v[(s) & 3]->position.x <= mx[0] && \
     !((t)->v[((s) >> 6) & 3]->position.y < mn[1]) && (t)->v[((s) >> 4) & 3]->position.y <= mx[1] && \
     !((t)->v[((s) >> 10) & 3]->position.z < mn[2]) && (t)->v[((s) >> 8) & 3]->position.z <= mx[2])

// std::vector<Tri*> as Walk uses it: push_back expands VC6's insert(end(), 1, x) inline, with _Construct,
// _Ucopy, _Ufill, _Destroy and size() left as calls (0x403140, 0x424320, 0x424350, 0x403130, 0x414460).

// FUNCTION: RALLYTROPHY 0x418760
// Collects the triangles below node n that overlap the query box and whose surface number is below limit.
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
// Collects the triangles of m that overlap the query box, through the tree when the model has one.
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
            // The box test is TriCollector::Overlaps per axis. Its inline cost leaves the fill insert (469 nodes) out of the budget, so 0x4bc680 is called
            // as in the original.
            hits.push_back(t);
        }
        t++;
    }
}

#include <string>
#include <math.h>
#include "sweep_query.h"
#include "tri_collector.h"


// FUNCTION: RALLYTROPHY 0x418b90
// Sweeps a sphere of radius r from org along dir against the collected triangles. Returns the fraction of dir at the first hit (1.0: none),
// in outPt the contact and in outN the normal. Without a hit outPt gets an uninitialised local, as in the original. dir = 0: Closest.
// What makes it match (tested step by step from traces, reference weights of hook 10725b42):
// - `continue` after the face hit instead of an else around the edge sweeps (922 -> 33, size 2054): the zero constant's web weighed 2 and had
//   only edi left, so outPt avoided edi (cost 100 * 2) and edge took it. With the continue its weight no longer counts against edi.
// - sph declared with e / dv, sm declared then assigned (33 -> 24, then the last 9 bytes): schedule of the sum.
// - `Vec3& n` in loop 1 as in loop 2: one more named local moves loop 2's n to a number whose sort key is above org's (n.x first).
// History: analysis/history/tri_collector.md
float TriCollector::Cast(float r, Vec3* org, Vec3* dir, Vec3* outPt, Vec3* outN)
{
    float d2 = dir->x * dir->x + dir->y * dir->y + dir->z * dir->z;
    if (d2 == 0.0f)
        return Closest(r, org, outPt, outN);
// e and dv are declared together as the sibling Closest 0x4193a0 declares lo / hi: the state-0 store comes first, as in the original.
    Vec3 e, dv;
    SceneSphere sph; // declared with e / dv (its EH state marker is a scheduling barrier)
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
        // fakematch: 2026-12-25 (iteration 363, untagged until now): the reference; with t->n at the three reads, or dv.Dot(t->n), 4 bytes differ.
        Vec3& n = t->n; // named as in the second loop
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
            continue; // an else around the edge sweeps gives other register choices (see above)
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
                *outN = e;
                *outN -= *outPt;
                *outN *= 1.0f / outN->Length();
            }
        }
    }
    return bestT;
}


// The state-4 local is unreferenced, so VC6 gives it a slot by symbol-table order, which depends on its name (bytes unchanged for every name); `p` gives
// the original's ebp-0xc.
// FUNCTION: RALLYTROPHY 0x4193a0
// Returns 0 when a collected triangle lies within r of pos, else 1.0. The first such triangle gives out (its closest point) and nrm, not the nearest.
// Loops use `continue` exits and declare-then-assign copies (SceneSphere P; P.center = *pos; P.radius = r; Vec3 lo, hi).
// Hit loop builds e1 by copy-ctor with pa/p1/p2 pointers up front; loop 2 walks headT itself; res copied last.
// res is a Vec3 and an unused Vec3 supplies EH state 4.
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
    Vec3 p; // unreferenced local (EH state 4; the original's unwind table shows this object): its frame slot follows the name, `p` gives ebp-0xc as the original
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
                *out = res;
            }
        } else {
            out->x = 0.0f;
            out->y = 0.0f;
            out->z = 0.0f;
        }
        if (nrm != 0) {
            if (hit == 0) {
                *nrm = found->n;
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
// Counts the collected triangles that face pos and lie within r of it. direction gets the unit sum of the vectors from their closest points to
// pos; point, normal and surf describe the first one.
// Use `if (...) continue;` exits, not nested ifs (each exit is an EH-state restore, which changes register weights).
// Copy-construct dv/e1/e2 at first use; `SceneSphere P; P.center = *pos; P.radius = r;`; lo/hi stay declare-then-assign.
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
        float dp = dv.Dot(t->n);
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
                *point = cp;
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
        // fakematch: 2026-12-25 (iteration 361, untagged until now): the doubles, the float copy of the length and the second use of zv are for the bytes only.
        // `s.Clear()` above with `s *= 1.0f / s.Length()` here, as in ContactList, differs in 9 bytes: x is squared before y, because about 57 numbers too few are taken in front (c2trace).
        double zv = s.z, yv = s.y;
        float len;
        double l = yv * yv;
        l += s.x * s.x;
        l += zv * zv;
        zv = sqrt(l);
        len = (float)zv;
        double k = 1.0f / len;
        s.x = (float)k * s.x;
        s.y = s.y * k;
        s.z = s.z * k;
    }
    *direction = s;
    return n;
}


// FUNCTION: RALLYTROPHY 0x419be0
// As Contact, but over the list `head` that the last Cast or Closest left.
// A `for (; t; t = t->next)` loop with `continue` exits keeps EH state 1 in dl; e1/e2 use the copy-ctor form.
// SceneSphere P is set up after the zero stores and before `t = head; n = 0;`.
// History: analysis/history/unk_418570.md
int TriCollector::ContactList(float r, Vec3* pos, Vec3* direction, Vec3* point, Vec3* normal, int* surf)
{
    Vec3 ss;
    float rr = r * r;
    ss.Clear();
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
        float dp = dv.Dot(t->n);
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
                *point = cp;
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
        ss *= 1.0f / ss.Length();
    }
    *direction = ss;
    return n;
}
