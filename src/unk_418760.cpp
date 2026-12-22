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
// NONMATCHING: RALLYTROPHY 0x418b90
// reason: register rotation in loop 1 (this/begin/first in esi/edi/ebp) and the prologue schedule; EH map, frame and control flow match
// Tried 2026-10-31: original builds dead Vec3 e1/e2/e3 edge vectors, a dead bounding sphere (struct with dtor), Vec3 mn/mx/q locals (all added, 423->322); still differs in regalloc: original keeps this/esi, org/ebx, chain/ebp and spills i,p to [esp+0x18]/[0x14]; tried volatile self, head/chain reorder, first/last order (no effect).
// Tried 2026-11-01 re-pass: float sums re-checked against asm (d2, plane num/den dots, normal length fixed to the original association; dead e3 = b-c); 322->326 insns differ is the cost of correct sums. d2 as double/volatile, bestT/chain/edge split decls, e1/e2 order, for-loop, folded operator chain: no gain; d2 stays on the x87 stack in the original (fcom then fsqrt) while ours spills it.
// Pass 2026-11-13 (r6418b90): 307 -> 253 insns differ (2140 -> 2157 bytes): hit test as if(fun) hit else edges (block layout), loop-2 iterates `volatile first` (orig keeps first/t in one [esp+0x10] slot, reloaded), loop bound hits.size() w/o p!=0, `Vec3 sm; sm = ...` default-ctor form. Rejected: non-volatile t (size 2059 but 373 insns), ScenePoint types (same bytes, only symbol names differ), mn/mx/bestT decl moves, extra self ptr, rv/else return shape.
// Pass 2026-11-16 (r29): 253 -> 251 insns differ (size unchanged 2157): `first = 0` declared before `Vec3 e`, chain test flipped to `if (chain == 0) first = t, chain = t; else last->next = t;`. Rejected: nesting/rv/else forms for the early return (epilogue still cloned), per-iteration `t = first` local (size 2085 but 312-352 insns: regalloc org/dir/t shuffles), chain/last decl moves, num-before-den.
// Pass 2026-11-17 (Q): 251 -> 199 insns differ (2138 -> 2124 bytes): `Vec3 sm; sm.x = org[0]; sm.x += e.x; sm.y = org[1]; sm.z = org[2]; sm.y += e.y; sm.z += e.z;` (x added on the x87 stack, y/z via int copy) matches the orig sum sequence. Rejected: ctor form Vec3 sm(org+e) (z,y,x order), operand swaps (canonicalised), sph.c per-component/reordered (orig keeps sm.x on x87 stack, stores sph.c.x last: unresolved).
// Round 2 (Q): 199 -> 181 insns (2124 bytes): `Vec3 mn, mx;` per-component org copies, `CTri* chain = 0;` declared before `first`, `p = hits.begin()` before the loop. Rejected: sph.c.x last via helpers (HalfCS/SC), chained/temp hx forms, int-copy sm forms, non-volatile first (2051 bytes but 361 insns).
// 2026-12-06 (rung 10): 2124 -> 2053 bytes (orig 2054), 1178 -> 1097 differing, 181 -> 103 insns differ; volatile and the second `chain` list variable gone. Evidence: the original stores `first` to its slot AND keeps it in ebp in loop 1 (`mov [esp+0x10],edx; mov ebp,edx`), and loop 2's entry jumps past the `mov ebp,[esp+0x10]` reload, so ebp and the slot are ONE variable that VC6 enregisters in loop 1 and keeps in memory in loop 2 (org wins ebx there). A diagnostic with extra org uses reproduced exactly that split; the natural lever is fewer `first` uses: `Vec3& n = first->n;` for the plane dots/q/point test. Also: `continue` exits in both loops, `num = first->d - num;` (fsubr), e3 = c - b (original order), `Vec3 e = org + dir * bestT` (temp passed straight to operator+), `bestT, bestTri, edge, hit` / `bestTri = first; edge = k;` store order. Open: callee-saved rotation in loop 1 (original this=esi, begin=edi, first=ebp; ours first=esi, this=edi, begin=ebp) and the prologue schedule it drags, tail `inv` kept on the FPU, edge loaded early at loop exit. Rejected: cc/ctor forms for sm/mn/mx (they drop org uses and give first ebx again: 173-385 insns), first declared after the loop-1 iterator (375), separate loop-2 iterator t (375), inline Append(first,last,t) and &first (no effect), m0..m2 mark pointers (no effect).
// 2026-12-06 (rung 2, Sonnet): 2053 -> 2054 bytes (size now equal), 1097 -> 470 differing, 103 -> 155 insns differ: `CTri** p = hits.begin();` moved up to sit after the mn/mx init, before the min/max compares (first drops out of ebp, now in a scratch reg in loop 1; position-sensitive: other spots give 523-545 at 2054 or 1097 at 2053). Rejected: tail inv via forceinline/struct/declare-then-assign/operand swap (identical output; orig keeps inv in memory), `last == 0` test, first/last decl moves above e/d2 (375-391 insns), self alias, i/p moved after sph/sm/dv.
// 2026-12-08 (rung 10, Opus, ~105 compiles, no gain, 470 kept): mapped the rotation: loop 1 orig this=esi/begin=edi/org=ebx/first=ebp, t=edx, s reuses this's reg; 470 basin gives t=esi, first=edx; 1097 basin (p after mn/mx -= r) gives t=edx right but first=esi/this=edi/begin=ebp, and its loop-1 body is otherwise identical after renaming (its `or ebp,-1` edge init and the tail both follow from begin's reg being free). Tail is the same kind of rotation (orig edge=ebp, bestTri=edx, zero=eax). No change (both basins): hits[i] / p[i] / *p++ / ++i / int i / for-scoped i, t at function scope, CTri*& t, int/ushort s, int** e / TVert** v / per-iteration copies of first in loop 2, first/last decl scan (11 spots), last-before-first, list-append flips/chains, Vec3 e default-ctor+assign, outN *= / compound forms, edge/bestTri def order, reorder.py over the prologue. Worse: separate loop-2 iterator (cur = first / = head / reuse last: coalesces with first, takes ebx, 1675-1683), first->n instead of n (1683), whole loop 1 as __forceinline helper (1098-1821), *(Vec3*)outN = bestTri->n (edge then gets ebp as orig, but 1286 overall).
// 2026-12-09 (rung 1, Sonnet, ~70 compiles + permute 190, no byte gain, 470 kept): retyped e/dv/mn/mx/hitPtV/q/n (e1-e3 as ScenePoint: 2030 bytes, 1749 differing, so Vec3) and the final tail vector to ScenePoint and declared the edge sweep as SweepSphereEdge (alternatename to _fun_004b4090): call sequence now equals the original (0x40b0c0 x2+1, 0x419f00, 0x4b4090 x3) but bytes unchanged at 470 (call targets are relocations). sm/sph.c as ScenePoint: 2050 bytes, 1626 differing (extra EH state), so they stay Vec3. Rejected: first=0 before e (488-540), *p reloads (CSE'd), list-append forms (483-1840), sph.c/edge/num/a decl moves (470-480), p-use raising. permute.py only found 115 insns via int-copy steering (1274 bytes), not applied.
// 2026-12-09 (iteration 121, rung 3b, Sonnet, ~65 compiles, no gain, 470 kept): register-ranking lever: `first = 0` hoisted to the top / before e (xor first,first then moves first to esi: this=edi/begin=ebp rotation, 143 insns but 1382 bytes at 2053; before e 488 bytes), reducing loop-2 first refs (fv/fe/fd/cur/n.d locals: byte-identical, CSE'd), raising this refs (size&&begin, head stores in loop: 2042-2061 bytes), `last == 0` list test, *p / hits[i] without t (473 / 1554), t decl/register/s ushort/tn ref/cmp negation (no change or worse). sph.c.x last (sph.c.y/z then .x, elementwise, interleaved, c=sm then c.x): x and y both stay on the x87 stack and size drops 4-12 bytes. Tail inv: separate len, declare-then-assign, double vx/inv, reversed stores, inline division: no change or worse (orig stores inv to memory with vx left on the stack).
// 2026-12-13 (iteration 143, rung 3b, ~42 compiles, no gain, 470/445 kept): lever (u)/(q) one-use locals: a/b/c TVert locals removed (pa..pc straight from first->v: 2053 bytes, 1191 differing, 423 lines), pb alone from first->v[1] (2053, 1273 / 314 lines; with p after mx += r: 1098 / 293 lines; size is off by one so not kept), t->sel without s (no change), accumulated-sum den/num/dn forms, num folded into tt (2058), double ll / double d2 (no change / 2058), while loop 2 (1789 bytes), pa/pb/pc and a/b/c reordered (474-569), bestT/edge/bestTri decl order (488), last==0 list test (2075), for-scoped i, sm.y/z mul order, dummy locals (no change). Best steered-free 2054-byte result stays 470/445.
// 2026-12-14 (iteration 155, rung 3b, ~65 compiles): 470 -> 466 differing (2054 bytes, insdiff --norm 445 lines unchanged): loop-1 dot written x-first (`dv.x * t->n.x + dv.y * t->n.y + dv.z * t->n.z`) now emits the original z-first fld/fmul order (the z-first spelling emitted x first). Model of the rotation (NOTES "esi, edi, ebx, ebp by use weight"): orig ranks t (scratch edx) > this esi > begin edi > org ebx > first ebp; the 470 basin ranks first (edx) > t esi > this edi > org ebx > begin ebp, the 1097 basin t edx > first esi > this edi > org > begin, so first is far too heavy in both; the prologue sm.y fld/fadd st(1) hunk and the tail bestTri/edge regs follow from it. No change: sm sum spellings (8, all canonical), Vec3 e, sph.c copy orders (reverse/yzx/interleaved: x,y,z all kept on x87, 2042-2046), first/last/p decl spots (v1-v8), 1-8 unused initialised locals, (*p) without t (473), `first = head` loop 2, address-taken first probes (optimised away). Tail: orig slots vz 0x14 < vy 0x18 < inv 0x1c (inv lightest; ours inv 0x14) and operand order follows the slot rank; vx/vy/vz *= inv, decl orders, const/double inv, CSE (1/len) forms: no change or worse. Worse: duplicated list-append arms (1711-1840).
// 2026-12-14 merge review: kept the x-first dot product: with it our build loads dv.z * n.z first and then dv.y * n.y, the original's instruction order (insdiff), so the float evaluation is the original's. 470 -> 466.
// Old history:
// reason: first draft; original frame 0xc4 keeps all pseudocode locals (no reuse), 0x418b90 EH states for Vec3 temps differ
// 2026-12-15 (iteration 225, 69 compiles): not count-sensitive: k = 0..63 unused typedefs at the TU top (64 compiles) and k = 1,9,17,33,50 right before the function all give 1626 differing; the 466 -> 1626 jump of iteration 224 is structural: it is the old 'sm/sph.c as ScenePoint' result (2050 bytes, 1626), now that Vec3 = ScenePoint the Vec3/ScenePoint split the 466 basin used is gone. insdiff --norm (435 lines): this/first rotation is edi/ebx/esi instead of esi/ebx/ebp, first=0 init and the sm sum schedule (orig keeps edx/eax copies in a different order, ours loads ebx fields first) differ from the prologue on.
// 2026-12-15 (iteration 226, ~22 compiles incl. Sky's TU): call sequence equals the original (0x40b0c0 x3, 0x419f00, SweepSphereEdge x3). Removing Vec3's user-written operator= (header probe, restored) gives back exactly 466 (2054 bytes). It is a class-level effect: with every Vec3 assignment in this file spelled member-wise (`sph.c.x = sm.x; ...`, TriCollector's P.c / lo / hi / res from pos[] / cp fields; a private-operator= probe shows no other use in the TU) the user-operator= class still gives 1626, and the member-wise sph.c copy is byte-identical to `sph.c = sm`. Locally the original copies sph.c like the user operator= (fst / fstp floats; the implicit one copies through eax), so 466 was the better basin, not the local form. Not kept (no gain). Needs a header decision (NOTES iteration 226).
// 2026-12-17 (iteration 256, math-level sweep): sqrtf at both sites: no change.
// 2026-12-19 (iteration 272, ~75 compiles): 1626 -> 1009 differing (2050 -> 2058 bytes, original 2054), raw insdiff 351 -> 108 -/+ lines;
// EH data now identical (ehcheck: same structure, no hints) and the loop-1 / loop-2 registers are the original's (this esi, begin edi,
// org ebx, first ebp, t edx; loop 2 pa edi / pb esi / pc ebp). Levers, all plain source: `TVert* a, b, c` loaded in a, b, c order (the
// c, a, b order put first in esi: the whole this/begin/first rotation came from it); the loop-1 cursor as Closest 0x4193a0 writes it
// (`unsigned i = 0; Tri** it = hits.begin(); for (; ...; i++, it++)`: t in edx); sm copy-constructed from org then `sm.x += e.x; ...`
// (y / z become the original's int copies; the inline `sm += e` loads e.y / e.z first); mn / mx as Closest's `lo = *(ScenePoint*)pos`
// (identical); `ScenePoint e; e = org; e += dir;` (declare-then-assign: the pushes and e / dv copies in the original order); the unreferenced
// state-7 local is `ScenePoint p` as in Closest (frame slot ebp-0xc like the original; EmptyD z7 gave -0x38); the dead sphere is
// SceneSphere (identical bytes and EH); `ScenePoint& n = first->n` without the identity cast (identical). Left: the state-0 store /
// `xor ebp,ebp` sits after the dv copies (original: first thing after the pushes), `n.x * org[0]` loads org first, and the tail: edge is
// enregistered in edi from its init (`or edi,-1`, original immediate store) so outPt gets ebp (+1 byte per use) and the zero / copy
// registers follow; vz / inv slots swapped. Tried (no gain): first / last before e or d2 (L5/L6 2007-2025 B), first/last after the cursor
// (2032), separate loop-2 iterator (2025-2029), it / i declaration orders and for-scoped forms, hits[i] without it, names of sm / the state-7
// local (bytes unchanged; the slot follows the name), sm declare-then-assign, `sm += e` (e first), first->n without n (2025 / 1681),
// edge / bestT / bestTri orders, `*(ScenePoint*)outPt = hitPtV`, `*(ScenePoint*)outN = bestTri->n`, inv * v and x-first sqrt sums (identical).
// Intermediate (kept here as a record): with the c, a, b order, sm / mn / mx forms and `it` between mn / mx and the compares: 2054 B, 421 differing, 299 lines.
// 2026-12-19 (iteration 276, ~30 compiles): 1009 -> 922 differing (2058 B, original 2054), raw insdiff 108 -> 96 -/+ lines; EH data
// unchanged (ehcheck --nonmatching: same structure). Kept: e and dv declared together and assigned afterwards (`ScenePoint e, dv;
// e = org; e += dir; dv = dir;`), the spelling of the exact sibling Closest 0x4193a0 (`ScenePoint lo, hi; lo = *(ScenePoint*)pos;
// hi = ...`): the state-0 store and its `xor ebp,ebp` zero now come first after the pushes, as in the original (dv copy-initialised
// later put them after the dv copies). Tried without gain: first / last declared between sph and sm (926 / 100), `org[0] * n.x`,
// `((ScenePoint*)org)->x` reads in num, `ScenePoint* n = &first->n` (all identical: the x term still loads org first), `edge`
// declared then assigned / renamed (hit, kind, side) and inv renamed (k, scale, il, f, rl): identical; `*(ScenePoint*)outN =
// bestTri->n` identical; edge declared after hitPtV (907, but its store then follows bestTri's, against the original's order: not
// kept). Left: the sm sum schedule (sm.z store before the e.x add), `n.x * org[0]` operand order, and the tail: edge in edi from
// `or edi,-1` (original: immediate store, edge loaded late into ebp, outPt in edi, the zero in eax from the outPt test on, esi the
// copy scratch), bestTri's reload in the loop latch instead of the exit block, vz / inv slots swapped.
// 2026-12-22 (iteration 298, ~20 compiles, nothing kept, 2058 / 922): sizegap: the +4 bytes are all the tail register choice (edge in edi
// from `or edi,-1`, outPt in ebp: +1 byte per [ebp+0] use, `test ebp,ebp`), no instruction is missing; `--resolve --hidden` empty, x87check
// 0 differing. Not a count tie: dropping one edge store (probe) or declaring edge after hitPtV / before bestT keeps edge in edi. Tail x87
// order (rule, NOTES 293 / 295): the original loads vx / vy / vz before inv in the three products, so its v ranks above inv; scalars named
// before inv cannot (ours: inv first). A file-local `struct { float x, y, z; } v` filled and summed through inline helpers and named only in
// the products gives exactly the original's x87 order (inline-only fields, then named after inv) but spills v.y / v.z to new slots
// (raw 96 -> 225, renaming v does not move them); the products through an inline ScaleTo(out, x, y, z, k) (identical), a NormTo helper with
// the differences as arguments (2043 B), the differences written out per use (2062 B): worse. Open: the outer-region rank of outPt vs edge.
float TriCollector::Cast(float r, float* org, float* dir, float* outPt, float* outN)
{
    float d2 = dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2];
    if (d2 == DAT_004e134c)
        return Closest(r, org, outPt, outN);
// 2026-12-19 (iteration 276): e and dv declared together as the exact sibling Closest 0x4193a0 declares lo / hi (previous lines
// `ScenePoint e;` and `ScenePoint dv = *(ScenePoint*)dir;`: commit bed2c18): the state-0 store comes first, as in the original.
    ScenePoint e, dv;
    e = *(ScenePoint*)org;
    e += *(ScenePoint*)dir;
    dv = *(ScenePoint*)dir;
    SceneSphere sph;
    ScenePoint sm = *(ScenePoint*)org; sm.x += e.x; sm.y += e.y; sm.z += e.z;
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
