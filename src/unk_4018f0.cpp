// Replay record list (0x4018f0-0x401b00), pointer holder and interpolated mesh set (0x401bb0-0x4021b0).
#include "unk_4018f0.h"
#include "unk_481390.h"
#include <math.h>
#include <vector>
bool FUN_004a6050(const char* name); /* file exists */

// FUNCTION: RALLYTROPHY 0x4018f0
void RecList::Append(RecNode* n)
{
    if (tail == 0) {
        head = n;
        tail = n;
        n->next = 0;
        return;
    }
    tail->next = n;
    tail = n;
    n->next = 0;
}

// FUNCTION: RALLYTROPHY 0x401920
BOOL RecList::Save(const char* name)
{
    if (count == 0)
        return TRUE;
    RecFile f;
    if (!f.Open(name, 0x82))
        return FALSE;
    BOOL r = WriteTo(&f);
    f.Close();
    return r;
}

// FUNCTION: RALLYTROPHY 0x4019e0
BOOL RecList::WriteTo(RecFile* f)
{
    int magic = 0x42420008;
    f->Write(&magic, 4);
    f->Write(&count, 4);
    f->Write(&extra, 4);
    for (RecNode* n = head; n != 0; n = n->next)
        f->Write(n, 0x5c);
    return TRUE;
}

// FUNCTION: RALLYTROPHY 0x401a40
BOOL RecList::Load(const char* name)
{
    if (!FUN_004a6050(name))
        return FALSE;
    RecFile f;
    if (!f.Open(name, 0x81))
        return FALSE;
    BOOL r = ReadFrom(&f);
    f.Close();
    return r;
}

// FUNCTION: RALLYTROPHY 0x401b00
BOOL RecList::ReadFrom(RecFile* f)
{
    int magic, n, ex;
    f->Read(&magic, 4);
    f->Read(&n, 4);
    f->Read(&ex, 4);
    if (magic == 0x42420008 && n != 0) {
        Stop();
        Reset();
        count = n;
        extra = ex;
        for (; n != 0; n--) {
            RecNode* r = Alloc();
            f->Read(r, 0x5c);
            Append(r);
        }
        return TRUE;
    }
    return FALSE;
}

// FUNCTION: RALLYTROPHY 0x401bb0
// SYMBOL: ??1?$vector@PAXV?$allocator@PAX@std@@@std@@QAE@XZ
// std::vector<T*>::~vector(), out of line; must be the real template instance (callers: stage.h StPtrVecOut,
// unk_40a850_query.h).
// History: analysis/history/unk_4018f0.md
template class std::vector<void*>;
typedef void Generated_401bb0();

// FUNCTION: RALLYTROPHY 0x401c10
MeshSet::MeshSet()
{
    owner = 0;
    elems = 0;
    count = 0;
    frames = 0;
    loop = 0;
}

// FUNCTION: RALLYTROPHY 0x401c30
MeshSet::~MeshSet()
{
    if (elems != 0) {
        for (int i = 0; i < count; i++) {
            if (elems[i].a != 0)
                delete[] elems[i].a;
            if (elems[i].b != 0)
                delete[] elems[i].b;
        }
        delete[] elems;
    }
    if (owner != 0)
        delete owner;
}

extern int DAT_00573bc0[];
extern float DAT_004e1348, DAT_004e134c;

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

// NONMATCHING: RALLYTROPHY 0x4021b0 (824 vs 824 bytes, 3 differing bytes, 3 insns differ; only the base/index operand order of the three idx normal loads: original [idx*12 + b], ours [b + idx*12])
// Tried 2026-11-15: volatile tail replaced by e2[] reads of a second e->dst alias (blocks store forwarding); a before d; operand order `x >= frames`; offsets computed in the loop body; float temp fr0 for the first fraction (314 -> 105 bytes, 116 -> 73 insns). Statement-order/decl/temp-local variants of idx/frames did not move the register swap.
// Tried 2026-10-30 night: plain double/int locals, cached frames, volatile stores, b-load sinking; best is union word only for the first RoundF + separate idx local + volatile reads of d[3..5] (177->151); still differs in register assignment (idx/frames swap esi/ebx), spilled offset slots and an extra 12-byte frame.
// Tried 2026-11-01 re-pass: normalize tail via volatile loads into locals z,y,x (151->116 insns); 13 more variants (offset placement, decl order, count local, clamp form, self ptr) all stay at 116; remaining diff is this/idx/frames register assignment (esi/edi/ebx) and offset-hoist order after the count test.
// 2026-11-18: first RoundF as inline asm `fistp indexSpline.words[4]` straight into the union word (r shares the spline high-word slot like the original): 105 -> 87 bytes. Failed (87/88/worse): idx==frames order, cached frames n (global/loop-only: +3..6 bytes), idx2/li split, last/nxt2 reuse, clamp reorders, f decl order, f without fr0 (93), register idx. idx/frames still esi/ebx swapped; f slot -0x14 vs original -0x18 (k loop counter does not share f's slot).
// 2026-12-05 rung 10 (~1900 variant compiles): 87 -> 3 bytes, and the union/inline-asm/raw-offset hacks are gone. Levers: (1) the hand offsets (idx*12 ...) were hiding typed keyframe references `e->a[prev]` taken straight off the element (no `a`/`b` pointer locals); VC6 hoists the *12 itself, in the order the NORMAL references are declared (prev, idx, nxt, nxt2: the idx/frames esi/ebx swap was this order); (2) the loop-head reload order (idx, nxt2, nxt) follows the POSITION reference order: idx after nxt and nxt2; (3) non-loop arm: nxt2 doubles as the last-frame limit (`nxt2 = frames - 1; ... if (nxt >= nxt2) nxt2 = nxt; else nxt2 = nxt + 1;`), which keeps the limit in edx; (4) `idx == frames`; (5) plain `double x` + RoundF give the original slot sharing without the union. Remaining: [edx+edi] vs [edi+edx] on the idx term of the three normal calls only. Measured: a term's offset becomes the base only when its pointer is a multi-use pointer LOCAL and the offset a compiler temp (`MeshVec* b = e->b` for some terms flips exactly those terms but also flips the spilled position terms); reference order (all 576 a/b orders), `*(e->b + idx)`, a hand `int oc` for the idx term, pointer vs reference, function/loop-scope b, one pointer local shared by both parts, an inline SplineVec(out, p0..p3) helper (binds right to left = order 3210) and indexed `elems[i]` loops (+5 bytes) do not give it.
// 2026-12-05 rung 10 last-mile (~700 variant compiles, still 3): the operand order is not in the expression: `idx[e->b]`, char/int/float hand adds, `idx + 0`, unsigned index, `e[0].b` all compile the same; so do element types (x/y/z struct or float[3] for a, b, both, or q1 alone) and a typed {pos, nrm} vertex for dst. Mechanism measured: the offset becomes the base only where the pointer is a register-resident VARIABLE used more than once (`MeshVec* nb = e->b;` with the idx term written `nb[idx].f[k]` in the three calls, no q1 reference): that gives exactly the original's loop body ([T+b] on the idx term only, positions untouched; nb through references also flips p1..p3). It then loses the pre-loop multiply order: VC6 finds the hoisted `*12` terms walking the loop backwards and emits them in reverse, so a direct `nb[idx]` in the calls is found first and idx*12 is emitted last (prev, nxt, nxt2, idx; original prev, idx, nxt, nxt2). All 384 combinations of position-reference order x which of q0/q2/q3 are references (every order) or direct stop at 26; mixing q1 reference and direct uses per call 109; q declarations moved above the position calls 560+; by-value-pointer inline helpers (SplineVec/SplineAt, forceinline or inline, positions/normals/both) 420+. Open: a source shape where idx's normal pointer is a multi-use variable AND idx*12 is first met between the nxt and prev terms going backwards.
// 2026-12-05 (math.h f-wrapper sweep): floorf instead of (float)floor is much worse (3 -> 576..618 bytes, size changes); not kept.
// 2026-12-06 rung 1 (5 compiles, still 3): nb = e->b in-loop with q1 via nb[idx] (declared first, last, all four q via nb, direct nb[idx].f[k] in the calls): same three operand-order hunks.
// 2026-12-08 rung 10 fresh eyes (~125 compiles of a /FAs probe copy, file unchanged, still 3): the orientation is not in the expression or its type: float* q1 = e->b[idx].f, e->b + idx, &e->b[idx], (const float*)e->b + idx*3 (both orders), (&e->a)[1][idx], an inline/forceinline KeyAt(v, i) accessor and a two-def pointer (v = e->a; ... v = e->b) all give the same bytes. [T+b] appears only when b is a pointer variable that is NOT copy-propagated (used twice; a single-use nb folds back to e->b, no flip). Hoisted *12 order = line of each term's last ref definition, but a term read through a multi-use nb is re-materialised at its uses, so idx*12 comes last and gets edx (slots stay right): two refs, three float& refs or direct uses of nb[idx], nb declared first or late, all hoist idx after q3 (21). Right hoist order plus flip only when nb feeds two DIFFERENT terms (q0 = nb[prev], q1 = nb[idx].f), but then prev flips too and the position idx/nxt/nxt2 terms flip (12); direct e->b[nxt]/[nxt2] in the calls with nb[idx] gives the right preheader but nxt2 before nxt (17); q0,q3,q2 refs + direct nb[idx] 5; int prev/nxt/nxt2 declaration order no effect.
// 2026-12-08 rung 2 (8 compiles, still 3): int-k NormSpl(sp,d,b,prev,idx,nxt,nxt2,k) helper x3 (+5 bytes, 574 differ), same with nb local, k loop over components (+8..11 bytes), At(nb,idx,k) helper for the idx term only (+9), nb multi-use with q0/q2/q3 refs and nb[idx].f[c] direct (109/112), float* nb with nb[idx*3+c] (109): none keep size with 3 differing.
// 2026-12-08 rung 7 (4 compiles, still 3): by-value MeshElem copy per element (+13 bytes, 548 differ), pointer-end loop (+4, 565), indexed elems[k] reference loop: no change to the swap. Also: indexed `elems[k]` reference loop 829/422 (merge note: omitted by the agent).
// 2026-12-08 rank pass (~75 compiles, still 3, source unchanged): registers are edi = e->b (multi-use) and edx/eax/ecx = idx*12 reloaded from [ebp-0x14]; only the idx normal term has the offset as base. Rank levers: idxN copy of idx (pre-loop at two spots, in-loop top, before q0, split decl/assign) all copy-propagate away (3, no effect); nb = e->b at loop top / before q0 / q2 / q3 x q0,q2,q3 each ref / direct / via nb x two ref orders with q1 = nb[idx].f[c]: best 101 differing, none under.
// 2026-12-09 rung 5 (permute 40 rounds x 24 seeded, reorder 12 rounds, declorder no groups, 14 own variants: register idx, while/do-while/up-counting loop, q1 first/q3 first, byte-offset pointer cast, qp pointer, const copy of idx, this->elems; still 3, source unchanged): no change moves the three [T+b] operand orders.
// 2026-12-09 rung 6 context (~100 compiles, still 3, source unchanged): NOT a symbol-table reactor. 0..30 unused `typedef int Tn;` at file top, after the includes, and 0..30 dummy static functions right before this one all give 3 differing bytes; so do a naked predecessor (two forms), an inline helper before it, an extra extern "C" declaration. Moving it to the file top breaks the unit (class members precede). No natural context lever left.
void MeshSet::Interp(float t)
{
    if (owner == 0)
        return;
    ((int*)owner)[5] = ((int*)&tint)[0];
    ((int*)owner)[6] = ((int*)&tint)[1];
    ((int*)owner)[7] = ((int*)&tint)[2];
    if (*(int*)&t < 0)
        t = 0.0f;
    else if (*(int*)&t > 0x3f800000)
        t = 1.0f;
    double x;
    float f;
    int prev, nxt, nxt2;
    x = (frames - 1) * t;
    float fr0 = (float)(x - floor(x));
    f = fr0;
    if (*(int*)&f < 0)
        f = 0.0f;
    else if (*(int*)&f > 0x3f800000)
        f = 1.0f;
    int idx = RoundF((float)floor(x));

    if (loop != 0) {
        x = frames * t;
        idx = RoundF((float)floor(x));
        if (idx == frames) {
            f = DAT_004e134c;
            idx = 0;
        } else {
            f = (float)(x - floor(x));
        }
        prev = idx - 1;
        nxt = idx + 1;
        nxt2 = idx + 2;
        if (prev < 0)
            prev = frames - 1;
        if (nxt >= frames)
            nxt -= frames;
        if (nxt2 >= frames)
            nxt2 -= frames;
    } else {
        if (idx < 0)
            idx = 0;
        nxt2 = frames - 1; // the last frame doubles as the clamp limit
        if (idx >= nxt2) {
            idx = frames - 2;
            f = DAT_004e1348;
        }
        if (idx < 1)
            prev = 0;
        else
            prev = idx - 1;
        nxt = idx + 1;
        if (nxt >= nxt2)
            nxt2 = nxt;
        else
            nxt2 = nxt + 1;
    }
    Vec3Slot sp;
    sp.x = f;
    sp.y = f * f;
    sp.z = f * f * f;
    MeshElem* e = elems;
    for (int k = count; k > 0; k--, e++) {
        // positions (a) then normals (b), each a Catmull-Rom spline over four keyframes
        const MeshVec& p0 = e->a[prev];
        const MeshVec& p2 = e->a[nxt];
        const MeshVec& p3 = e->a[nxt2];
        const MeshVec& p1 = e->a[idx];
        float* d = e->dst;
        d[0] = sp.Spline(p0.f[0], p1.f[0], p2.f[0], p3.f[0]);
        d[1] = sp.Spline(p0.f[1], p1.f[1], p2.f[1], p3.f[1]);
        d[2] = sp.Spline(p0.f[2], p1.f[2], p2.f[2], p3.f[2]);
        const MeshVec& q0 = e->b[prev];
        const MeshVec& q1 = e->b[idx];
        const MeshVec& q2 = e->b[nxt];
        const MeshVec& q3 = e->b[nxt2];
        d[3] = sp.Spline(q0.f[0], q1.f[0], q2.f[0], q3.f[0]);
        d[4] = sp.Spline(q0.f[1], q1.f[1], q2.f[1], q3.f[1]);
        d[5] = sp.Spline(q0.f[2], q1.f[2], q2.f[2], q3.f[2]);
        float* e2 = e->dst; float q = e2[5]*e2[5] + e2[4]*e2[4] + e2[3]*e2[3];
        int bits = *(int*)&q;
        int r = DAT_00573bc0[(bits >> 12) & 0xfff] + 0x3f800000 + (-(int)((bits * 2 + 0x81000001U) & 0xfe000000) >> 2);
        r &= 0x7fffffff;
        float inv = *(float*)&r;
        e2[3] *= inv; e2[4] *= inv; e2[5] *= inv;
    }
}
