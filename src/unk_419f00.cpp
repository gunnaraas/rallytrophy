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
// Typed ColTri members (v, n, d, c); the sqrt result needs the named float `len`.
// History: analysis/history/unk_419f00.md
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
// Counted `for (int i = nTris; i != 0; i--)` with `t++`; read vertices as t->v[k] at each use; `maxy << 2`, not `maxy
// * 4`. In AXIS clear mini/maxi before the loads (spills minz to the stack like the original).
// History: analysis/history/unk_419f00.md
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
