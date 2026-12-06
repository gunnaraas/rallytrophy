// Collision model helpers (0x419f00, 0x41b190-0x41b990).
#include <string>
#include "unk_419f00.h"
#include <math.h>

extern "C" void fun_004bd000(void* p);
extern float DAT_004e1348;
struct ColSrc { int f[11]; char flag; };

// FUNCTION: RALLYTROPHY 0x419f00
// SYMBOL: ??HScenePoint@@QBE?AU0@ABU0@@Z
ScenePoint ScenePoint::operator+(const ScenePoint& other) const
{
    return ScenePoint(x + other.x, y + other.y, z + other.z);
}

// FUNCTION: RALLYTROPHY 0x41b190
ColModel::~ColModel()
{
    if (verts) delete[] verts;
    if (wverts) delete[] wverts;
    if (tris) delete[] tris;
    delete[] ints;
    if (centers) delete[] centers;
    if (root) {
        root->Dtor();
        fun_004bd000(root);
    }
}

// FUNCTION: RALLYTROPHY 0x41b250
void ColModel::ClearInts()
{
    int* p = ints;
    int n = nInts;
    if (0 < n) {
        for (; n != 0; n--) *p++ = 0;
    }
}

// point * M (rows at stride 16, translation at +48) into result, a hand-written x87 block in the original.
inline void ColTransform(float* result, const float* point, const float* matrix)
{
    __asm mov ecx, point
    __asm mov edx, matrix
    __asm mov eax, result
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+16]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+20]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+24]
    __asm fxch st(2)
    __asm faddp st(5), st
    __asm faddp st(3), st
    __asm faddp st(1), st
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+32]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+36]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+40]
    __asm fxch st(2)
    __asm faddp st(5), st
    __asm faddp st(3), st
    __asm faddp st(1), st
    __asm fxch st(2)
    __asm fadd dword ptr [edx+48]
    __asm fxch st(1)
    __asm fadd dword ptr [edx+52]
    __asm fxch st(2)
    __asm fadd dword ptr [edx+56]
    __asm fxch st(1)
    __asm fstp dword ptr [eax]
    __asm fstp dword ptr [eax+8]
    __asm fstp dword ptr [eax+4]
}

inline void ColCross(const float* ca, const float* cb, float* cresult)
{
    __asm mov ecx, ca
    __asm mov edx, cb
    __asm mov eax, cresult
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx]
    __asm fxch st(2)
    __asm fsubp st(5), st
    __asm fsubp st(3), st
    __asm fsubp st(1), st
    __asm fxch st(2)
    __asm fstp dword ptr [eax]
    __asm fstp dword ptr [eax+4]
    __asm fstp dword ptr [eax+8]
}

// FUNCTION: RALLYTROPHY 0x41b270
// 2026-12-04 (rung 7): raw offsets replaced by typed ColTri members (v, n, d, c); the dec-before-spills diff stayed until the sqrt result got a named float `len` (~45 variants total), then exact.
// 2026-11-16 (Kimi, 2 rounds, 24 candidates): end-pointer, centre-pointer and index induction, counter recomputed from pointers, aggregate loop state, inline-helper body, scope destructors, first-loop local reuse, counter types and guard forms. Best was 6 insns at 695 bytes; nothing beat 1 insn.
// Tried 2026-10-31 re-pass (11->1 insn): vertex loop as plain `for (k = n; k != 0; k--)` (fixes je/setup), Dot arg v[0] re-derived from tr+0x28,
// Length as local c=z,b=y,a=x via `ColVec* q`, e1 from `float* p1 = &v[1]->x` (reproduces the dead add eax,4); only `dec ebx` still sits
// before the two [ebp+8]/[ebp+0xc] pointer spills instead of after. Tried while/do/--i/i>0/unsigned/volatile c,tr,i/pointer-arith c++/tr++ order, permute -r 40 (no MATCH, best 1).
// 2026-11-14 pass (~30 more variants, still 1 insn): i-- inside for-comma/body-top/while/early --i, c++ before tr++, tr++/c++ folded into the call, comma increments, reusing n/k/i, m/t as loop vars, do-while (size 687), if-break loop (worse). idiom.py found no source form for dec-after-spills.
// 2026-11-16 pass (~25 more, all 1 insn or worse): m/t reused as loop pointers (86+ insns), counter as while/if-break/do-while-guard/i-- in body, ptr-arith forms, unsigned i, nTris cached, c/t order: dec stays before the spills.
// 2026-11-16 pass 2 (~20 more, all 1 insn or worse): ++tr/tr+=1/i-=1/i=i-1, decl order, n3 copy + if/do-while(--i) (moves mov ebx,esi and still dec first), while+i-- at end, reorder.py on loop body (no gain), idiom.py -e 'mov [..],reg; dec; jne' = 0 hits.
// 2026-11-16 pass 3 (11 more, no gain): store-placement rule probes (c-first/ptr-arith/tmp-next increments, no-op use of tr/c after increments, address-taken tr/c): original spills sit BEFORE dec like the preheader ones sit between test and je only when not sunk; no source form found.
// 2026-11-16 pass 4 (~18 variants): inline-helper advances (ref-param Adv/Dec: 702 bytes, 45 insns; value-returning NxT/NxC/Dc before/after dec, in for-update, temps): all still 1 insn, dec before spills.
// 2026-11-18: ~20 more (params m/t as the walked cursors with typed local copies: 698-715 bytes, 26-87 insns; cursors as for-comma vars, tr/c/i decl order, n as counter, i = i - 1, all-ref Nx3/Nx2 helpers: 702 bytes, 45 insns). Only b4 (n as counter) and the base keep 7 bytes; dec still precedes the two spills.
// 2026-12-03: ref alias of tr, c-before-tr, decl swap, byte-pointer advance, double n: 7 bytes or worse; dec still precedes the spills.
void ColModel::Transform(float* m, float* t)
{
    float M[16] = { m[0], m[1], m[2], 0.0f, m[4], m[5], m[6], 0.0f, m[8], m[9], m[10], 0.0f, t[0], t[1], t[2], 1.0f };
    int n = nVerts;
    ColVert* d = wverts;
    ColVert* s = verts;
    for (int k = n; k != 0; k--) {
        {
            ColTransform(&d->x, &s->x, M);
            s++;
            d++;
        }
    }
    ColTri* tr = tris;
    ColLocal* c = centers;
    for (int i = nTris; i != 0; i--) {
        ColVert** v = tr->v;
        float* p1 = &v[1]->x;
        ColVec e1 = { p1[0], p1[1], p1[2] };
        e1 -= *(ColVec*)&v[0]->x;
        ColVec e2 = *(ColVec*)&v[2]->x;
        e2 -= *(ColVec*)&v[0]->x;
        ColCross(&e1.x, &e2.x, &tr->n.x);
        ColVec* q = &tr->n;
        {
            float c = q->z, b = q->y, a = q->x;
            float len = (float)sqrt(a * a + b * b + c * c);
            *q *= DAT_004e1348 / len;
        }
        tr->d = tr->n.Dot(*(ColVec*)&tr->v[0]->x);
        ColTransform(tr->c, &c->x, M);
        tr++;
        c++;
    }
}

// FUNCTION: RALLYTROPHY 0x41b530
void ColModel::FreeVerts()
{
    if (verts) delete[] verts;
    if (centers) delete[] centers;
    verts = 0;
    centers = 0;
}

// One axis of the selector: index (0-2) of the vertex with the smallest and the largest coordinate c.
#define AXIS(c, mini, maxi) \
    { \
        mini = 0; \
        maxi = 0; \
        lo = t->v[0]->c; \
        hi = t->v[0]->c; \
        if (lo > t->v[1]->c) { \
            mini = 1; \
            lo = t->v[1]->c; \
        } else { \
            if (t->v[1]->c > hi) { hi = t->v[1]->c; maxi = 1; } \
        } \
        if (lo > t->v[2]->c) { \
            mini = 2; \
        } else { \
            if (t->v[2]->c > hi) maxi = 2; \
        } \
    }

// FUNCTION: RALLYTROPHY 0x41b590
// Was: NONMATCHING (see the history lines below)
// Tried 2026-10-30 night: swapped compare shape (`lo > v1` else-arm, `v1 > hi`), hi loaded separately from lo, shared lo/hi locals, int mins/maxes, partial result kept in maxx, pointer-based loop, v2 re-read from v[]; 115->61 insns differ; still differs: original keeps the tri pointer in ebp with the counter spilled, ours spills the pointer; x/y/z register reuse (esi/edi/ebx) differs.
// Tried 2026-11-01 re-pass: ~45 variants (induction pointer v as loop var with +16 steps, base 0x28/0x2c/0x30, for/while/end-pointer loops, volatile t/n/v0/v1, volatile v[1] reloads (matches the original's per-use reload, 413 bytes), separate xb/yb temps, unsigned char flags, lo/hi hoisting, combos); 61 insns stay (best 60 with volatile t); VC6 always spills the tri pointer and uses ebp as the shl/or scratch, original keeps the pointer in ebp and the counter spilled, so min/max registers rotate; Y/Z combine as shl 6/shl 4 instead of lea/or/shl.
// Tried 2026-11-15 (r14): while (n--) + t = v + 0x14 step gives exact size 412 (352 differing bytes, 61 insns); if/else, v[1] temps, init order, v-as-induction (+12 TVert*), t-relative store, hi=lo=: no gain.
// Tried 2026-12-04 (rung 7): typed ColTri/ColVert members (AXIS(x/y/z), t->v+1 induction, t->pad12 store), no raw offsets: still 412 bytes, 352 differing (61 insns). ~14 more variants (for/do-while/end-pointer, v0/v1 locals, hi=lo= chain, init order): none better; index/for(i) loops and end-pointer loops are worse (396-404).
// 2026-12-05 (rung 10): exact (352 -> 0 differing bytes). Four changes: the counted `for (int i = nTris; i != 0; i--)` loop with `t++` as in Transform (VC6 makes the &t->v[1] induction pointer itself); vertices read as t->v[k] at every use instead of v0/v1 locals; `maxy << 2` instead of `maxy * 4` (VC6 distributes the multiply form over the << 4); and the clears before the loads in AXIS (`mini = 0; maxi = 0; lo = ..; hi = ..`), which spills minz to the stack like the original.
void ColModel::ComputeSel()
{
    ColTri* t = tris;
    for (int i = nTris; i != 0; i--) {
        int minx, miny, maxx, maxy;
        int minz, maxz;
        float lo, hi;
        AXIS(x, minx, maxx)
        maxx = maxx << 2 | minx;
        AXIS(y, miny, maxy)
        maxx |= (maxy << 2 | miny) << 4;
        AXIS(z, minz, maxz)
        t->sel = (unsigned short)(unsigned char)(maxz << 2 | minz) << 8 | maxx;
        t++;
    }
}

// FUNCTION: RALLYTROPHY 0x41b730
void ColModel::BuildTree(int minTris)
{
    if (nTris >= minTris) {
        root = new ColNode;
        if (!root->Build((TriMesh*)this)) {
            if (root) {
                root->Dtor();
                fun_004bd000(root);
            }
            root = 0;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x41b7f0
// ColHolder derives from ColPtr, whose inline constructor clears the flag: the flag store then precedes the
// EH state-0 store (base constructed) as in the original. A ColPtr member with flag(0) in the init list cannot.
// SYMBOL: ??0ColHolder@@QAE@PAUColOwner@@H@Z
ColHolder::ColHolder(ColOwner* o, int x)
{
    ColSrc* s = (ColSrc*)o->meshes.At(0);
    p = new ColModel(s, x);
    f[0] = s->f[0]; f[1] = s->f[1]; f[2] = s->f[2]; f[3] = s->f[3];
    f[4] = s->f[4]; f[5] = s->f[5]; f[6] = s->f[6]; f[7] = s->f[7];
    f[8] = s->f[8]; f[9] = s->f[9]; f[10] = s->f[10];
    flag = s->flag;
}

// FUNCTION: RALLYTROPHY 0x41b8c0
// SYMBOL: ??0ColHolder@@QAE@PAUColOwner@@HH@Z
ColHolder::ColHolder(ColOwner* o, int a, int b)
{
    ColSrc* s = (ColSrc*)o->meshes.At(0);
    p = new ColModel(s, a, b);
    f[0] = s->f[0]; f[1] = s->f[1]; f[2] = s->f[2]; f[3] = s->f[3];
    f[4] = s->f[4]; f[5] = s->f[5]; f[6] = s->f[6]; f[7] = s->f[7];
    f[8] = s->f[8]; f[9] = s->f[9]; f[10] = s->f[10];
    flag = s->flag;
}

// FUNCTION: RALLYTROPHY 0x41b990
ColPtr::~ColPtr()
{
    delete p;
}
