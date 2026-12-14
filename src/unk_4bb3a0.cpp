// 0x4bb3a0: sweep a segment-vs-sphere test over a scene node's model triangles.
#include <string>
#include "unk_41d7d0.h"
#include "unk_4bb3a0.h"

class TraceMat {
public:
    TraceMat() {}
    ~TraceMat() {}
    void SetInverseOf(const float* src);   // original: FUN_00472c90
    float m[16];
};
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
__forceinline void AddTo(Vec3& a, const Vec3& b) { a.x = a.x + b.x; a.y = a.y + b.y; a.z = a.z + b.z; }
__forceinline void Sub3(float* o, const float* a, const float* b) { o[0] = a[0] - b[0]; o[1] = a[1] - b[1]; o[2] = a[2] - b[2]; }
struct GV3 { float v[3]; GV3() {} ~GV3() {} };
struct TraceGuard { ~TraceGuard() {} };
extern SegmentInfoGlobal DAT_00581de8;
extern int DAT_00581e28;
extern float DAT_00581e20;
extern float DAT_004e134c, DAT_004e1348;
extern double DAT_004e2a98; // 0.0001
char __cdecl PointInTri(float* pt, float* n, char* a, char* b, char* c);   // original: FUN_004b3ee0
int __cdecl TriTestA(void* model, unsigned short* tri, void* verts, float* pt);   // original: FUN_004bba10
float __cdecl TriTestB(void* model, unsigned short* tri, void* verts, float* pt); // original: FUN_004bbb30

// NONMATCHING: RALLYTROPHY 0x4bb3a0
// Logic complete; original keeps the node in ebx and 0 in edi, and orders the translation dot-products differently (1662 vs 1635 bytes).
// Tried 2026-10-30 night: AddTo inline vec add, copy-init Vec3, switch(DAT_00581e28), d/e/facing in dead param slot, GV3 memory diff vectors, TraceMeshPart nTris at 0x0e, guard first, reversed dot order; still differs: original keeps 0 in edi (i=0 CSE'd with push 0/cmp), c/rad reloaded from [ebx+0xc4] without address CSE, translation dot loads w[14] first, stack slot order.
// Re-pass 2026-11-01: all 15 float sums re-associated to the asm fadd order (m12-14, d, df, tri d, ef, t, second, den; rounding fix, score unchanged 251 insns); also tried zero-in-edi (i/volatile z at top), set/list/seg/guard declaration order, volatile list load: no change or worse.
// Pass 2026-11-13 (big-function agent): 252 -> 206 insns differ, size 1616 -> 1633 (orig 1635). Kept: sphere centre/radius read straight from the node (CC/RAD macros), parts[i] re-read per member, p = tv+24 via the re-read, dir pointer for the first sphere dot and first loop dot, if(cnt) do-while. Rejected: zero-in-edi via i declared early (pools 0 but spills i), inlined dq, named SegmentInfo fields, dir for the 2nd loop dot. Still open: 0 pooled in edi / node in ebx, tv kept in a stack slot with tris in ebx, 2nd loop dot lea of &s[9].
// Pass 2026-11-15 (r15): 206 -> 204 insns differ (per-iteration loads reordered: model, tri, p, then twoSided); zero-in-edi/i-early/list-size/CC-form/df-without-q variants all no gain or worse.
// Pass 2026-11-17 (ws3): 204 -> 202 (guard declared after loc); df accumulate/CC pointer/reordered, twoSided in loop/inline, list re-read via n, hoisted size: no gain or worse.
// Pass 2026-12-06 (rung 10, Sonnet): 1155 -> 912 differing bytes (1633 -> 1644; instruction diff lines 255 -> 153). The first ~170 instructions now match exactly (node in ebx, 0 pooled in edi, `cmp esi,edi`, prologue order). Levers: (1) NO nParam reference hack: d is a plain `float d` declared after the Xform block, so VC6 puts d/t and the Xform temps in the dead [ebp+8] param slot by itself; param named n directly (no copy). (2) TraceGuard g declared FIRST (EH state store before the At call, 0 shared via edi). (3) `unsigned i = 0;` declared inside the `if (-RAD <= d ...)` block BEFORE `Vec3 q` (any later spot or `for (unsigned i = 0;...)` loses the pooled 0; the cost is one early store of i that the original does at the loop head). (4) seg declared inside the list/set block so esi is free for list. (5) Sub3 forceinline for df = q - centre gives `fld q.x; fsub centre`. (6) dq as one inline expression in the if (RAD loaded first), t >= DAT_004e134c, TriTestA returns int (test eax,eax). Open: the early i store, begin held in ebx at the loop head (tv/p regs follow), s[13]+RAD operand order (orig fld s[13]; fadd RAD), first loop dot via direct s[9..11] while 2nd dot uses a lea &s[9] (CSE of s+9 with `dir` defeats it), tail `jne/jmp` shape of the cnt loop.
// 2026-12-08 (rung 3, ~20 compiles, no change kept): d <= s[13] + RAD operand forms (RAD + s[13], cast, named sl local: never the original's fld s[13]; fadd RAD); unsigned i = 0 placement (after best 1649, top of function, const z0, while loop: no gain); caching list->begin() in a local gives 1631 (4 short) but 913 differing: the original keeps begin in ebx (spilled) and reloads tv into ebx, ours keeps begin in edx and tv in edi; 7 tv declaration positions no help.
// 2026-12-09 (rung 2, ~70 compiles): kept (insdiff --norm 153 -> 147): `DAT_00581e20 >= DAT_004e1348` for the final return test (original operand order; removes the jne/jmp return hop), den test and t-range as nested ifs (original pops den inline), and the first dot product inside the condition `twoSided != 0 || (d = ..., d <= 0)` (original tests twoSided before the dot). Size stays 1645 vs 1635. Tried without gain: p = tv + 6 (1631, but tv takes ebx and tri spills; 223-229 lines), tv/tri/model/cnt/verts declaration orders, tv/cnt declared outside the loops, tv address-taken/volatile/char*/unsigned pun, dots via p[-6], r*r >= eq / !(eq > r*r) / inline eq (flips fcompp polarity but adds fcomp st(1) pop or fst), final return via local/goto/cast, early-return else form, for/while forms of the cnt loop. Open: tv should live in a stack slot with tri in ebx (allocator gives ebx to tv as soon as tv is a real local), i in the pooled-zero edi with slot -0x10.
// 2026-12-13 (iteration 133, rung 3b, ~380 compiles incl. a 360-permutation search): kept (insdiff --norm 123 -> 111, differing bytes 926 -> 917, size still 1645 vs 1635): p = tv+24 declared inside `if (cnt != 0) {` (original computes it after the cnt test) and the per-iteration decls reordered cnt, tv, verts, model, twoSided, tri (all 360 orders of the six tried; best 111). Tried without gain: PartAt() forceinline accessor for parts[i] (original reloads parts[i] 3x, ours CSEs; no change), p = tv + 6 inside the block (1625 bytes, 122). Open: original keeps list->begin in ebx and spills tv to a slot, p = lea [tv_slot+24] after the test (ours holds tv in edi and stores it to the param slot), early i store, s[13]+RAD operand order.
// 2026-12-14 (iteration 150, rung 3b, ~18 compiles, no change kept): tv dropped for p[-6] (1615, 159 lines, worse), p = tv + 6 again (1625, 120), -RAD/-r compare as !(d < -r), first dot with d += , while form of the i loop, for(;;) form of the cnt loop, tv/model/twoSided order, t/t2/den declared at outer scope: all unchanged (1645, 111 lines). Left: begin in ebx with tv spilled, early i store, s[13]+RAD operand order.
// 2026-12-14 (iteration 156, rung 3b, ~28 compiles): kept (insdiff --norm 111 -> 107, differing bytes 917 -> 909, size still 1645 vs 1635): `s[13] + nf[0x31]` for the sphere-limit test (fixes the original's fld s[13]; fadd RAD operand order) and `dir[0] * tv[0]` for the third dot term. Tried without gain: sl reference for s[13] (113), dir[4], `p` declared first in the iteration (155), while(cnt) with if dropped (115), den test as !(a > b) / >=, r*r >= eq / !(r*r < eq) (fcomp st(1)+fstp instead of fcompp), early-declared i with `for (i = 0;`, best before i, vector reference, dir for the other two loop dots (111). `dir[0] * p[-6]` gives size 1643 but 126 lines/919 bytes (kept dir[0]*tv[0]). Left: early i store, begin in ebx with tv spilled and p = lea [tv_slot+24], den-fail pop inline (ours shares the pop with the loop tail: extra jmp hop), fxch before fcompp, tv held in edx (orig) vs reloaded (ours), copy-register rotation at the hit copy.
// 2026-12-14 merge review: NOT kept: `s[13] + nf[0x31]` spells RAD differently from the `-RAD` in the same test only to steer the operand order (steering); dir[0] alone measures 917 / 111 (no gain), so the file is unchanged.
float __cdecl TraceNodeSweep(TraceNode* n)
{
    float* nf = (float*)n;
    TraceGuard g;
    std::vector<float*>* list = n->triData;
    TraceMeshSet* set = ((TraceMeshOwner*)&n->pad124)->At(0);
    SegmentInfo loc;
    if (list != 0 && set != 0) {
        SegmentInfo* seg = &DAT_00581de8;
        if ((n->flags & 4) == 0) {
            if ((n->flags & 8) == 0)
                return DAT_004e1348;
            TraceMat m;
            float* w = nf + 0x18;
            m.SetInverseOf(w);
            m.m[12] = -(w[14] * w[2] + w[13] * w[1] + w[12] * w[0]);
            m.m[13] = -(w[14] * w[6] + w[13] * w[5] + w[12] * w[4]);
            m.m[14] = -(w[14] * w[10] + w[13] * w[9] + w[8] * w[12]);
            Xform(loc.a, DAT_00581de8.a, m.m);
            Xform(loc.b, DAT_00581de8.b, m.m);
            loc.Update();
            seg = &loc;
        }
        float* s = (float*)seg;
#define CC(k) (((float*)n)[0x2e+(k)])
#define RAD (((float*)n)[0x31])
        float d;
        float* dir = s + 9; d = CC(2) * dir[2]; d = CC(1) * dir[1] + d; d = CC(0) * dir[0] + d; d = d - s[12]; // chained: VC6 re-associates the one-expression sum
        if (-RAD <= d && d <= s[13] + RAD) {
        unsigned i = 0;
            Vec3 q = *(Vec3*)(s + 3);
            AddTo(q, d * *(Vec3*)(s + 9));
            GV3 dfv; float* df = dfv.v;
            Sub3(df, &q.x, &CC(0));
            if (df[1] * df[1] + (df[2] * df[2] + df[0] * df[0]) <= RAD * RAD) {
                float best = 1.0f;
                for (; i < list->size(); i++) {
                    unsigned cnt = set->parts[i]->nTris;
                    float* tv = (*list)[i];
                    char* verts = (char*)set->parts[i]->verts;
                    float* model = (float*)set->parts[i]->model;
                    unsigned twoSided = ((int*)model)[0x27] & 1;
                    unsigned short* tri = set->parts[i]->tris;
                    if (cnt != 0) {
                        float* p = (float*)((char*)(*list)[i] + 24);
                        do {
                            if (twoSided != 0 || (d = p[-4] * s[11], d = p[-5] * s[10] + d, d = s[9] * tv[0] + d, *(int*)&d <= 0)) {
                                float r = p[1];
                                float* sd = s + 9; d = s[11] * p[0]; d = sd[1] * p[-1] + d; d = sd[0] * p[-2] + d; d = d - s[12];
                                if (-r <= d && d <= r + s[13]) {
                                    Vec3 w = *(Vec3*)(s + 3);
                                    AddTo(w, d * *(Vec3*)(s + 9));
                                    GV3 efv; float* ef = efv.v;
                                    ef[0] = w.x - p[-2]; ef[1] = w.y - p[-1]; ef[2] = w.z - p[0];
                                    float t;
                                    float den;
                                    float eq = ef[0] * ef[0]; eq = ef[2] * ef[2] + eq; eq = ef[1] * ef[1] + eq;
                                    float t2;
                                    if (eq <= r * r
                                        && (t = (s[5] * p[-4] + s[4] * p[-5] + tv[0] * s[3]) - p[-3],
                                            t2 = s[8] * p[-4], t2 = s[7] * p[-5] + t2, t2 = s[6] * tv[0] + t2,
                                            (t2 - p[-3]) * t <= DAT_004e134c)
                                        ) {
                                        den = s[2] * p[-4] + s[1] * p[-5] + s[0] * tv[0];
                                        if (DAT_004e2a98 <= (float)fabs(den)) {
                                            t = -(t / den);
                                            if (t >= DAT_004e134c && t <= DAT_004e1348) {
                                                Vec3 hit = *(Vec3*)(s + 3);
                                                AddTo(hit, t * *(Vec3*)s);
                                                if (PointInTri(&hit.x, tv, verts + tri[0] * 0x2c, verts + tri[1] * 0x2c, verts + tri[2] * 0x2c)) {
                                                    switch (DAT_00581e28) {
                                                    case 0:
                                                        if (t < best)
                                                            best = t;
                                                        break;
                                                    case 1:
                                                        if (t < best && TriTestA(model, tri, verts, &hit.x))
                                                            best = t;
                                                        break;
                                                    case 2:
                                                        DAT_00581e20 = TriTestB(model, tri, verts, &hit.x) + DAT_00581e20;
                                                        break;
                                                    }
                                                    if (DAT_00581e20 >= DAT_004e1348)
                                                        return DAT_004e134c;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                            cnt--;
                            p += 8;
                            tri += 3;
                            tv += 8;
                        } while (cnt != 0);
                    }
                }
                return best;
            }
        }
    }
    return DAT_004e1348;
}
