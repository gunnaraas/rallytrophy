// Car body vs. triangle-list collision.
#include "unk_41ca70.h"
#include "unk_402d70.h"

extern float DAT_004e1348;

inline void Xform(float* result, const float* point, const float* matrix, const float* trans)
{
    __asm {
        mov ecx, point
        mov edx, matrix
        mov eax, result
        mov ebx, trans
        fld dword ptr [ecx]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+16]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+20]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+24]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+32]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+36]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+40]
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

// Adds the edge e to the lower or upper corner of the box, per component, by the sign bit of e
// (the same helper as Car::FUN_004581f0's in unk_4581f0.cpp).
inline void Extend(const Vec3& e, Vec3& mn, Vec3& mx)
{
    unsigned int sign = 0x80000000;
    unsigned int sx = *(unsigned int*)&e.x;
    float a = e.x;
    if (sign & sx) { float t = a; t = t + mn.x; mn.x = t; } else { float t = a; t = t + mx.x; mx.x = t; }
    unsigned int sy = *(unsigned int*)&e.y;
    float b = e.y;
    if (sign & sy) { float t = b; t = t + mn.y; mn.y = t; } else { float t = b; t = t + mx.y; mx.y = t; }
    unsigned int sz = *(unsigned int*)&e.z;
    float c = e.z;
    if (sign & sz) { float t = c; t = t + mn.z; mn.z = t; } else { float t = c; t = t + mx.z; mx.z = t; }
}

// Outcode of a vertex against the six box planes, cached in the vertex's flag word (0x100 = computed).
static inline unsigned int VertMask(TVert* v, const CPlane* pl)
{
    unsigned int c = v->pad;
    if (c == 0) {
        c = CPMask::Mask(&pl[0].n.x, &v->x);
        v->pad = c | 0x100;
        return c;
    }
    return c & 0x3f;
}

#define NEG(f) (*(unsigned int*)&(f) & 0x80000000)

static __forceinline void Record(CHit*& hit, CTri* t, const Vec3& cp, const Vec3& n)
{
    hit->tri = t;
    hit->pt.x = cp.x;
    hit->pt.y = cp.y;
    hit->pt.z = cp.z;
    hit->n.x = n.x;
    hit->n.y = n.y;
    hit->n.z = n.z;
    hit++;
}

// original: FUN_0041ca70
// NONMATCHING: RALLYTROPHY 0x41ca70
// 2026-11-16 r27 (not kept): literal `return 0` early exits + late `result` gave 695 -> 683 insns but left the exact size (3423 -> 3408) and +6 bytes. Original has 4 ret: its first exit reuses the entry `xor eax,eax` zero in eax, so its epilogue differs and is not merged; ours keeps zero in edx, exits merge (2 ret). Lever: get the entry zero into eax.
// NONMATCHING: size now equal (3423) but frame is 8 bytes smaller (0x170 vs 0x178) and register roles differ (original keeps &ax in edi and &pos in a spill slot, t in memory, hit in esi)
// 2026-11-13: flat `while (it != end)` + `if (head == 0) return 0;` (early epilogue now inline like the original), mask pass fixed (c0/c1 = Mask result, `while (cur)`), top-level `int result`, hit/mt/nTris/t/cnt/gen decl order: +47 -> 0 bytes, 711 -> 695 insns differ; pl[] stays at -0xfc vs -0x100, op*/op+ plane code still differs
// Tried 2026-10-31: base pointer bp=&box->mn for mn/mx/ctr/rad (b+4 as in the original), mn/mx select-then-store form, extra Vec3 (EH state 5 before pl), decl-order sweeps of mn/mx/ex/ey/ez/bp; 772->752 insns; still differs: frame 12 bytes smaller (original keeps sphR, one more spill, locals at different slots), early b==0 return is an inline epilogue (original has 4 separate return epilogues, ours merges them).
// 2026-11-04: EH stores/calls now identical to the original: sph is a CPlane (sph.d = bp[9] is kept), Tri3 has an empty ctor/dtor + Init() so ta/tb are states 15/16 declared before the loop, pt is a ScenePoint (operator+ = 0x419f00 ScenePoint), `if (head == 0) return 0;` before the model pass. Remaining: frame 0x170 vs 0x178 (result/cnt/t slot reuse), epilogue/register roles.
// Tried 2026-11-01 re-pass: overlap test as `a >= lo && b <= hi` through a forceinline In() (752->751, +13 bytes); the original preloads the second vertex value (fld tv4->y; fld tv6->y; jb pops it) which no helper signature, temp pair, double args, & or ! forms reproduced; ey/ez chains (original hoists fld ey before the sign test, mov ecx,[ey]) unchanged by float/unsigned temps; x87 mnemonic streams otherwise agree.
// 2026-12-06 (agent t2, ~45 compiles, not kept unless noted): kept `nHits = 0; if (b == 0) return nHits; int result = 0;` (2810 -> 2806 bytes, size equal). Not kept: literal `return 0` on every exit + flat while loop + `if (head == 0) return 0;` (3410 bytes; same code as nested form); literal early exits + late `int result` after Init (3463 bytes, +40, but then both ehvec_dtor calls and the early b==0 epilogue line up with the original: the original returns result only at the end, from a spilled zero at [ebp-0x104]); wrapping pl/sph in an inner scope (3385 bytes; dtor lands before the head test but the final dtor disappears); `Vec3& AX = ax` alias, `const Vec3& tn = t->n` hoist, head/tail decl moves (no effect or worse). Open: the original keeps the entry zero in eax and &ax in edi (lea edi,[ecx+0x20]) and `t` in the dead q slot [ebp+8] with &t->n in ebx; ours puts the zero in edx.
// 2026-12-09 (loop 97, rung 1, structural, ~75 compiles): insdiff --norm 1472 -> 1131 lines (size 3423 -> 3383, 2806 -> 2915 bytes: the size moved, judge by lines). BEHAVIOUR FIX: both list appends did `tail = t; tail->next = t` (t->next = t, a self-loop); now `if (head == 0) head = t; else tail->next = t; tail = t;` as the original (pass 1 duplicates `tail = t` into both arms). Structure now as the original: literal `return 0` exits, sph then pl declared after the head test (EH 5 -> ehvec), `int result` after HashMap::Init, `mx = mn` before the ex selects, ey/ez through the Extend helper of unk_4581f0.cpp (sign word + loaded edge; a plain `a + mn.x` body is 1239), box test as preloaded x87 locals `yb`/`ya` in nested ifs (as TriCollector::Contact 0x419770), mask pass with a VertMask() helper (same as 0x41d7d0's Mask) iterating `scan` and relinking a saved `cur`, plane d as `pt.x * n.x + ...` (gives the original's n.z-first loads), `int touch = dd <= rr` (setle, as 0x419770), memberwise hit stores (a Vec3 `hit->pt = cp` made three strength-reduced hit pointers), `tn = &t->n` (ebx as the original), for loops with `t = t->next, gen++`, `result = 2` before `nHits = cnt`. CPMask::Mask / Tri3::Init are 0x41ba60 / 0x4b5920 (CarBody::PlaneMask / CShape::Init): names only. Left (register map, not structure): edi holds &pos where the original keeps &ax (so the entry zero lands in edx and the plane code differs); the first-loop `it` gets ebx where the original spills it to [ebp+8]; in the main loop t wins edi and m is spilled (biased +4) where the original spills t to [ebp+8] and keeps m in edi (a probe without the six `hit->tri = t` stores flips it; e-key, w0..w2, loop-form, copy-variable, decl-order variants do not). Not kept: ScenePoint/POD copies of t->c (EH state 0x11 / hoisted), Vec3& or float* alias for ax (spilled), by-value ScenePoint sphere helper (not inlined), unsigned index loop (jbe), two-return VertMask (c spilled).
// 2026-12-09 (loop 98, rung 2, ~80 compiles): insdiff --norm 789 -> 706 (size 3383 -> 3394 of 3423). Kept: `Vec3 cp` declared once before the loops (after ta/tb) while `Vec3 nrm` stays in the Overlap block: the original's frame (0x178) has nrm in its own slot at ebp-0xa0 instead of sharing the plane temporaries' slot, cp shares; `pl[0].n = az` before the plane-0 `pt =` (n-first for plane 0 only: 750 -> 706; other planes worse); first loop caches `end` in a local. Steering lead, NOT kept (not exact): `pl[3].d = -(pt.x * ax.x + pt.y * ax.y + pt.z * ax.z)` (or `pt.x * -ax.x + ...`) raises ax's use count so VC6 keeps &ax in edi and the entry zero in eax as the original (first 370 lines then match): 706 -> 672/666 lines; the same for az/ay planes, or d via az for plane 0/1, is worse. Open register map: the original keeps &az in ebx for planes 0-1 and &pos spilled at [ebp+8] (ours: &pos in ebx, &az spilled); in the first loop `it`/`end` both spilled ([ebp+8], [ebp-0x30]) and in the main loop t spilled / m in edi (ours the reverse): these cost ~9/14/12 bytes at the Find/Init/Overlap calls. No effect: Vec3 alias or `const ScenePoint& P` for pos/az, `&pos.x` vs `&pos` spelling, `return nHits`/zero locals for the entry zero, do-while mask loop (the original keeps the entry test), c0/c1/c2 mask locals, TVert* locals, AxisPlanes helper (911+), address-taken t, m/gen declaration moves.
// Merge review 2026-12-09: the old `Vec3 dead;` steering local (EH state 8) removed: insdiff --norm (autojunk off, fixed tool) 825 -> 789 without it, base was 1202. The list-append self-loop fix verified against the original (no `mov [reg+0x14],reg` self store).
// 2026-12-09 (iteration 122, rung 3b, ~60 compiles): insdiff --norm 706 -> 628 lines (size 3394 -> 3389 of 3423, 2927 -> 2484 differing bytes). Kept (all natural, behaviour-neutral): `pl[0].d` and `pl[3].n` written through az.x / -ax.x member reads (more source references to ax/az: VC6 then keeps &ax in edi and the entry zero in eax as the original, the earlier `-(...)` steering without its fchs); `dx/dy/dz = m->c - t->c` (m first); one-expression `VertMask(v0) & VertMask(v1) & VertMask(v2)`. Tried, no gain: the same member-read form for pl[1]/pl[2]/pl[4]/pl[5] n or d (+10..+90 lines), pl[0].n after pl[0].d, a Record() forceinline helper for the six hit stores (same bytes: no t-count change), e0/e1/e2 locals for t->e (+4), m as `&mt[n]` index, while/do-while outer loop (same), end() in the loop test (same), rr via float/double temp or swapped (same), c0/c1 separate mask locals. Open: &az is not an address candidate (az.x reads are this+off), so pos wins ebx and &az is spilled where the original keeps &az in ebx and &pos at [ebp+8]; original accumulates `c = M0; c &= M1; c &= M2` in ebx with each inline result in eax/ecx, ours keeps c in memory in the one-expression form (lines fewer, structure worse); main loop still has t in edi and m spilled.
// Merge review 2026-12-09: kept the statement form `c = M0; c &= M1; c &= M2;` (the original's structure; 638 lines, 3385 bytes,
// 2481 differing) instead of the one-expression mask (628 lines, 2484 differing); the Record() helper is kept (byte-neutral, six uses).
// 2026-12-13 (iteration 135, rung 3b, ~50 compiles): insdiff --norm 638 -> 574 lines (size 3385 -> 3401 of 3423, differing bytes 2481 -> 2898: shifted, judge by lines). Kept: `pl[3].n = -ax` (the original has the unary-minus call there: call count now 39 = 39), VertMask with two returns (mask loop now matches the original's c-in-ebx shape), `te1 = t->e[1]` hoisted (two uses; te0/te2/all three are worse). Tried, no gain: t/m register flip via tc/tr/td/tcx/mc locals, `tail == 0` for the second head test (loop test at top, +9 bytes, 582), pl[0]/pl[2]/pl[3] n/d spellings (597-664), first-loop it/end/decl-order variants, inner loop forms (572-584). Cause of the remaining -22 bytes: the original keeps t spilled in [ebp+8] and m in edi, with the outer loop entered by `jmp` to a bottom test (head != 0 not elided); ours keeps t in edi, no entry jmp.
// Merge review 2026-12-13: `int* te1` (only e[1] hoisted out of the loop) is steering and was not merged; without it `pl[3].n = -ax` is worse (652 lines), so only the VertMask two-return form is kept: 638 -> 623 lines, 3385 -> 3381 bytes.
// 2026-12-14 (iteration 148, rung 3b, ~38 compiles): insdiff --norm 623 -> 544 lines (size 3381 -> 3401 of 3423, differing bytes 2482 -> 2805: shifted, judge by lines). Kept: `int e1 = (int)t->e[1]` hoisted out of the inner loop (two uses, Find+Insert; e[0] alone 577, e[2] 617, e[0]+e[2] 553, all three 619, e[1] declared inside the Overlap block 623; position among the loop-top locals is irrelevant) and `int result = 0` declared at the top (544 vs 545; result after the entry zeros). Tried, no gain: shared `CTri* t` for the first/main/mask loops (548-627), me0..me2 hoists of m->e (same), end() in the first loop test, nTris/mt inline (620), VertMask(t, i, pl) index form (identical code: VC6 CSEs v), pl[3].n = -ax / pl[1] / pl[5] memberwise / pl[0].d via pl[0].n (574-772), `int c`, `!c`, cur declared with c (same). Left: mask loop keeps c in memory because v takes ebx (original: c in ebx, v re-read from scan->v[i] after each call); main loop still t in edi / m spilled, no entry jmp.
// Merge review 2026-12-14 (iteration 148): NOT merged. The `int e1 = (int)t->e[1]` hoist is asymmetric (only edge 1 of three; like the rejected te1 hoist) and raised differing bytes (2482 -> 2805); the `int result = 0` move alone is 2481 bytes / 622 lines, not worth moving the declaration away from its use.
// 2026-12-14 (iteration 162, rung 3b, ~13 compiles): nothing kept; insdiff --norm stays 961 lines (size 3381 of 3423, 2482 differing). Tried: index loop `list[i]` for the first pass (3388 bytes, 963 lines: sub/sar count test, not the original's pointer compare), `while (it != end) t = *it++` (3379, 964), `tail == 0` for the second head test (3393, 981; fewer-line only with the old baseline), `pl[3].n = -ax` (3383, 1042), w0..w2 as inline `&m->v[i]->x` (1022), `touch` local removed (3376, 972), `Vec3 mn, mx` declared before ex/ey/ez (984), `tn` local removed (identical). Still open: original keeps `it` in [ebp+8]/`end` in [ebp-0x30] in the first loop (ours: it in ebx) and &pos in ebx for planes 2-5 (ours &pos spilled to [ebp+8], this copy in ebx).
int ColBody::Collide(TriCollector* q, int unused)
{
    CBox* b = box;
    nHits = 0;
    if (b == 0) {
        return 0;
    }
    float* bp = b->mn;
    Vec3 ex = ax;
    Vec3 ey = ay;
    Vec3 ez = az;
    Vec3 mn, mx;
    ex.x = (bp[3] - bp[0]) * ex.x;
    ex.y = (bp[3] - bp[0]) * ex.y;
    ex.z = (bp[3] - bp[0]) * ex.z;
    ey.x = (bp[4] - bp[1]) * ey.x;
    ey.y = (bp[4] - bp[1]) * ey.y;
    ey.z = (bp[4] - bp[1]) * ey.z;
    ez.x = (bp[5] - bp[2]) * ez.x;
    ez.y = (bp[5] - bp[2]) * ez.y;
    ez.z = (bp[5] - bp[2]) * ez.z;
    Xform(&mn.x, bp, &ax.x, &pos.x);
    mx = mn;
    if (NEG(ex.x)) mn.x = mn.x + ex.x; else mx.x = mn.x + ex.x;
    if (NEG(ex.y)) mn.y = mn.y + ex.y; else mx.y = mn.y + ex.y;
    if (NEG(ex.z)) mn.z = mn.z + ex.z; else mx.z = mn.z + ex.z;
    Extend(ey, mn, mx);
    Extend(ez, mn, mx);

    // keep the triangles whose box overlaps the body's box
    CTri* head = 0;
    CTri* tail = 0;
    CTri** it = (CTri**)q->hits.begin();
    CTri** end = (CTri**)q->hits.end();
    for (; it != end; it++) {
            CTri* t = *it;
            unsigned int s = t->sel;
            float yb = t->v[(s >> 4) & 3]->y;
            float ya = t->v[(s >> 6) & 3]->y;
            if (ya >= mn.y && yb <= mx.y) {
                float xb = t->v[s & 3]->x;
                float xa = t->v[(s >> 2) & 3]->x;
                if (xa >= mn.x && xb <= mx.x) {
                    float zb = t->v[(s >> 8) & 3]->z;
                    float za = t->v[(s >> 10) & 3]->z;
                    if (za >= mn.z && zb <= mx.z) {
                        t->v[0]->pad = 0;
                        t->v[2]->pad = 0;
                        t->v[1]->pad = 0;
                        *t->e[1] = 0;
                        *t->e[0] = 0;
                        *t->e[2] = 0;
                        t->next = 0;
                        if (head == 0) {
                            head = t;
                            tail = t;
                        } else {
                            tail->next = t;
                            tail = t;
                        }
                    }
                }
            }
    }
    if (head == 0) {
        return 0;
    }
    {
            CPlane sph;
            CPlane pl[6];
            ScenePoint pt;
            Xform(&sph.n.x, bp + 6, &ax.x, &pos.x);
            sph.d = bp[9];
            pl[0].n = az;
            pt = *(ScenePoint*)&(bp[2] * az) + *(ScenePoint*)&pos;
            pl[0].d = pt.x * az.x + pt.y * az.y + pt.z * az.z;
            pt = *(ScenePoint*)&(bp[5] * az) + *(ScenePoint*)&pos;
            pl[1].n = -az;
            pl[1].d = pt.x * pl[1].n.x + pt.y * pl[1].n.y + pt.z * pl[1].n.z;
            pt = *(ScenePoint*)&(bp[0] * ax) + *(ScenePoint*)&pos;
            pl[2].n = ax;
            pl[2].d = pt.x * ax.x + pt.y * ax.y + pt.z * ax.z;
            pt = *(ScenePoint*)&(bp[3] * ax) + *(ScenePoint*)&pos;
            pl[3].n.x = -ax.x; pl[3].n.y = -ax.y; pl[3].n.z = -ax.z;
            pl[3].d = pt.x * pl[3].n.x + pt.y * pl[3].n.y + pt.z * pl[3].n.z;
            pt = *(ScenePoint*)&(bp[1] * ay) + *(ScenePoint*)&pos;
            pl[4].n = ay;
            pl[4].d = pt.x * pl[4].n.x + pt.y * pl[4].n.y + pt.z * pl[4].n.z;
            pt = *(ScenePoint*)&(bp[4] * ay) + *(ScenePoint*)&pos;
            pl[5].n = -ay;
            pl[5].d = pt.x * pl[5].n.x + pt.y * pl[5].n.y + pt.z * pl[5].n.z;

            // keep the triangles not entirely outside one of the planes
            CTri* scan = head;
            head = 0;
            tail = 0;
            while (scan != 0) {
                CTri* cur = scan;
                unsigned int c = VertMask(scan->v[0], pl);
                c &= VertMask(scan->v[1], pl);
                c &= VertMask(scan->v[2], pl);
                scan = scan->next;
                if (c == 0) {
                    cur->next = 0;
                    if (head == 0) {
                        head = cur;
                    } else {
                        tail->next = cur;
                    }
                    tail = cur;
                }
            }

            if (head == 0) {
                return 0;
            }
            ColModel* model = box->model;
            model->Transform(&ax.x, &pos.x);
            model->ClearInts();
            DAT_00508510.Init();
            int result = 0;
            Tri3 ta, tb;
            Vec3 cp;
            CHit* hit = hits;
            CTri* mt = (CTri*)model->tris;
            int nTris = model->nTris;
            int cnt = 0;
            int gen = 1;
            for (CTri* t = head; t != 0; t = t->next, gen++) {
                CTri* m = mt;
                const float* v0 = &t->v[0]->x;
                const float* v1 = &t->v[1]->x;
                const float* v2 = &t->v[2]->x;
                const Vec3* tn = &t->n;
                ta.Init(v0, v1, v2, &tn->x, t->d);
                for (int n = nTris; n != 0; n--, m++) {
                        float rr = (m->r + t->r) * (m->r + t->r);
                        float dx = m->c[0] - t->c[0], dy = m->c[1] - t->c[1], dz = m->c[2] - t->c[2];
                        float dd = dz * dz + dy * dy + dx * dx; // original sums z,y then x
                        int touch = *(int*)&dd <= *(int*)&rr;
                        if (touch) {
                            const float* w0 = &m->v[0]->x;
                            const float* w1 = &m->v[1]->x;
                            const float* w2 = &m->v[2]->x;
                            if (ta.Overlap(w0, w1, w2, &m->n.x, m->d)) {
                                Vec3 nrm;
                                if (*m->e[0] != gen && ta.EdgeDist(w0, w1, &cp.x, &nrm.x) < DAT_004e1348) {
                                    *m->e[0] = gen;
                                    Record(hit, t, cp, *tn); cnt++;
                                }
                                if (*m->e[1] != gen && ta.EdgeDist(w1, w2, &cp.x, &nrm.x) != DAT_004e1348) {
                                    *m->e[1] = gen;
                                    Record(hit, t, cp, *tn); cnt++;
                                }
                                if (*m->e[2] != gen && ta.EdgeDist(w2, w0, &cp.x, &nrm.x) != DAT_004e1348) {
                                    *m->e[2] = gen;
                                    Record(hit, t, cp, *tn); cnt++;
                                }
                                tb.Init(w0, w1, w2, &m->n.x, m->d);
                                if (DAT_00508510.Find((unsigned int)m, (int)t->e[0]) == 0 && tb.EdgeDist(v0, v1, &cp.x, &nrm.x) < DAT_004e1348) {
                                    DAT_00508510.Insert((unsigned int)m, (int)t->e[0]);
                                    Record(hit, t, cp, *tn); cnt++;
                                }
                                if (DAT_00508510.Find((unsigned int)m, (int)t->e[1]) == 0 && tb.EdgeDist(v1, v2, &cp.x, &nrm.x) < DAT_004e1348) {
                                    DAT_00508510.Insert((unsigned int)m, (int)t->e[1]);
                                    Record(hit, t, cp, *tn); cnt++;
                                }
                                if (DAT_00508510.Find((unsigned int)m, (int)t->e[2]) == 0 && tb.EdgeDist(v2, v0, &cp.x, &nrm.x) < DAT_004e1348) {
                                    DAT_00508510.Insert((unsigned int)m, (int)t->e[2]);
                                    Record(hit, t, cp, *tn); cnt++;
                                }
                            }
                        }
                }
            }
            if (cnt != 0) {
                result = 2;
                nHits = cnt;
            }
            return result;
    }
}
