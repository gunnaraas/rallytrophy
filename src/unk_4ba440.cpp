// Merged translation unit (0x4ba440..0x4bbdef): former unk_4ba440.cpp + unk_4bb260.cpp + unk_4bb3a0.cpp (iteration 164 TU audit).
// Evidence: 0x581de8 (SegmentInfoGlobal), 0x581e20 (float), 0x581e24/0x581e28 (int) are referenced only from this range
// (0x4bb231/0x4bb251 in 0x4ba440, 0x4bb2a0..0x4bb376, 0x4bb3f7..0x4bb97f), so they are file-statics of one source file.
// Shadow caster hierarchy, view frustum, dynamic mesh (0x4ba440-0x4bb240).
#include <string>
#include "unk_4ba440.h"
#include <math.h>
#include <string.h>

// Hand-written x87 blocks (inline assembler in the original; the pointers live in stack locals).
// Point times a 4x4 row-vector matrix, translation in row 3.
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

inline void XformSelf(float* o, const float* p, const float* m)
{
    __asm {
        mov ecx, p
        mov edx, m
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
        fstp dword ptr [ecx]
        fstp dword ptr [ecx+8]
        fstp dword ptr [ecx+4]
    }
}

// Vector times the rotation part of the matrix.
inline void Rot(float* o, const float* p, const float* m)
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
        fstp dword ptr [eax]
        fstp dword ptr [eax+4]
        fstp dword ptr [eax+8]
    }
}

extern float DAT_004e134c;
extern float DAT_004e1348;

// FUNCTION: RALLYTROPHY 0x4ba440
// Three empty-destructor members (header) reproduce the original EH state 3 after the base constructor.
ShadowObject::ShadowObject()
{
    type = 2;
    kind = 0;
    Reset();
}

// FUNCTION: RALLYTROPHY 0x4ba4a0
void ShadowObject::Reset()
{
    id = 1;
    q128.a = 1.0f;
    q128.b = 1.0f;
    q128.c = 1.0f;
    q128.d = 1.0f;
    f138[0] = 0; f138[1] = 0; f138[2] = 0; f138[3] = 0;
    f148[0] = 0; f148[1] = 0; f148[2] = 0; f148[3] = 0;
    f158 = 1000.0f;
    f15c = 1.0f;
    f160 = 0;
    f164 = 1.0f;
    f168 = 0;
    f16c = 3.1415927f;
    f170 = 3.1415927f;
    f174 = 1.0f;
    float* w = world.m;
    w[3] = 0; w[2] = 0; w[1] = 0;
    w[7] = 0; w[6] = 0; w[4] = 0;
    w[11] = 0; w[9] = 0; w[8] = 0;
    w[14] = 0; w[13] = 0; w[12] = 0;
    w[15] = 1.0f; w[10] = 1.0f; w[5] = 1.0f; w[0] = 1.0f;
}

// FUNCTION: RALLYTROPHY 0x4ba580
ShadowObjectB::ShadowObjectB()
{
    kind = 1;
}

// FUNCTION: RALLYTROPHY 0x4ba5a0
ShadowCaster::ShadowCaster()
{
    kind = 2;
}

// FUNCTION: RALLYTROPHY 0x4ba5f0
ShadowObject::~ShadowObject()
{
}

// FUNCTION: RALLYTROPHY 0x4ba600
// SYMBOL: ??_GShadowObject@@UAEPAXI@Z
typedef void Generated_4ba600();

// FUNCTION: RALLYTROPHY 0x4baf40
// SYMBOL: ??0DynamicMesh@@QAE@XZ
DynamicMesh::DynamicMesh()
{
    f0 = 0;
    verts = 0;
    tris = 0;
    nVerts = 0;
    nTris = 0;
    obj = 0;
    f18 = 0;
    f1c = 0;
    f24 = 0;
    f28 = 0;
    f2c = 0;
    f30 = 0;
    f34 = 0;
    f10 = 0;
}

// FUNCTION: RALLYTROPHY 0x4baf70
// SYMBOL: ??0DynamicMesh@@QAE@ABV0@@Z
DynamicMesh::DynamicMesh(const DynamicMesh& o)
{
    Copy(&o);
    f10 = 0;
}

// FUNCTION: RALLYTROPHY 0x4bafe0
DynamicMesh* DynamicMesh::Copy(const DynamicMesh* o)
{
    nVerts = o->nVerts;
    f0 = o->f0;
    f18 = o->f18;
    f24 = o->f24;
    f1c = o->f1c;
    nTris = o->nTris;
    verts = new SceneVertex[nVerts];
    tris = new unsigned short[nTris * 3];
    memcpy(verts, o->verts, nVerts * sizeof(SceneVertex));
    memcpy(tris, o->tris, nTris * 3 * 2);
    f28 = 0;
    f2c = 0;
    f30 = 0;
    f34 = 0;
    obj = 0;
    return this;
}

// FUNCTION: RALLYTROPHY 0x4baf90
DynamicMesh::~DynamicMesh()
{
    if (verts)
        delete[] verts;
    delete[] tris;
    if (obj)
        delete obj;
}

// FUNCTION: RALLYTROPHY 0x4bb130
StageAnimatorBase::StageAnimatorBase()
{
    id = -1;
}

// Copies one 3-float vector through pointers; VC6 keeps the stores (a plain member copy gets folded into the subtract).
static __forceinline void CopyVec3(float* d, const float* s)
{
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
}

// Scale a vector in place / dot product with the operand order of the original (see Update).
static __forceinline void Scale3(float* v, float s)
{
    v[0] *= s;
    v[1] *= s;
    v[2] *= s;
}

static __forceinline float Dot3(const float* p, const float* q)
{
    return p[2] * q[2] + p[1] * q[1] + p[0] * q[0];
}

// FUNCTION: RALLYTROPHY 0x4bb170
// Segment b-a, its length and unit direction, and the plane distance of a along it.
// Exact: dir[1]/dir[2] are stored after len and scaled through Scale3, so dir is re-read from memory; Dot3(a, dir)
// gives the a*dir operand order.
// fakematch: `*p + 0` is the only form that makes VC6 emit `fld len; fdivr 1.0f` instead of `fld 1.0f; fdiv len`.
// 2026-12-09 iteration 114: tried plain 1.0f/len, const& Scale3, Len3 helper, Div3/Recip helpers, `this` alias (size ok,
// but fdiv not fdivr), int/double literals: none give fdivr; `*(len*1.0f)` is equally steering.
// History: analysis/history/unk_4ba440.md
void SegmentInfo::Update()
{
    CopyVec3(diff, b);
    float x = diff[0] - a[0];
    diff[0] = x;
    float y = diff[1] - a[1], z = diff[2] - a[2];
    diff[1] = y;
    diff[2] = z;
    len = (float)sqrt(diff[2] * diff[2] + diff[1] * diff[1] + diff[0] * diff[0]);
    dir[0] = x;
    dir[1] = y;
    dir[2] = z;
    float* p = &len; // fakematch: len read through a pointer so VC6 reloads it for the reciprocal
    Scale3(dir, 1.0f / (*p + 0)); // fakematch: see above
    dist = Dot3(a, dir);
}

// original: 0x4ba620 etc. follow

struct FrW { float x, y, z; FrW(float a, float b, float c) { x = a; y = b; z = c; }
    void operator*=(float s) { x *= s; y *= s; z *= s; }
    float Len() { float l = y * y + z * z; return l + x * x; } };

// FUNCTION: RALLYTROPHY 0x4ba620
// FrW (ctor z=1.0f, inline operator*=, Len() = y*y + z*z, then + x*x), then f = sqrt(w.Len()); radius = f.
// History: analysis/history/unk_4ba440.md
void ViewFrustum::Init(FrustumDevice* device)
{
    ViewFrustum* self = this;
    device->SetupFrustum(this);
    camera = device->GetCameraMatrix();
    for (int i = 0; i < 6; i++) {
        ScenePoint t = *(ScenePoint*)&planes[4*i] * planes[4*i+3];
        XformSelf(&t.x, &t.x, self->camera);
        float* P = &planes[4*i]; float* T = &tplanes[4*i];
        Rot(&tplanes[4*i], &planes[4*i], self->camera);
        float q = t.y * T[1];
        q = t.z * T[2] + q;
        q = t.x * T[0] + q;
        T[3] = q;
        if (T[0] < DAT_004e134c) idx[i] = 0; else idx[i] = 3;
        if (T[1] < DAT_004e134c) idx[i+6] = 1; else idx[i+6] = 4;
        if (T[2] < DAT_004e134c) idx[i+12] = 2; else idx[i+12] = 5;
    }
    farD = -planes[7];
    nearD = planes[3];
    FrW w(planes[10], planes[18], 1.0f);
    float f = farD;
    w *= f;
    f = (float)sqrt(w.Len());
    radius = f;
}

// A vector with an empty destructor and the out-of-line operator- (0x414330): the live copy gives the original its EH frame.
struct FrVec { float x, y, z; ~FrVec() {} FrVec operator-(const FrVec& o) const; };

// FUNCTION: RALLYTROPHY 0x4ba830
int ViewFrustum::TestSphere(const SceneBounds* b, const float* m)
{
    if (b->flags & 1) {
        FrVec pt;
        Xform(&pt.x, &b->c.x, m);
        const float* cam = camera;
        FrVec dv = {pt.x - cam[12], pt.y - cam[13], pt.z - cam[14]};
        float d2 = dv.z * dv.z + dv.y * dv.y + dv.x * dv.x;
        if (d2 < b->d * b->d)
            return 1;
        float r = radius + b->d;
        if (d2 > r * r)
            return 0;
        float f = dv.z * cam[10] + dv.y * cam[9] + dv.x * cam[8];
        if (f < nearD - b->d)
            return 0;
        float fs = farD + b->d;
        if (*(int*)&f > *(int*)&fs)
            return 0;
        int i = 0;
        const float* p = &tplanes[8] + 1;
        for (; i < 4; i++, p += 4) {
            if (pt.z * p[1] + pt.x * p[-1] + pt.y * p[0] + b->d < p[2])
                return 0;
        }
    }
    return 1;
}

// Sign test of a float through its bit pattern (the original masks 0x80000000).
static inline int Negative(float f)
{
    float v = f;
    return (*(unsigned int*)&v & 0x80000000) != 0;
}

// FUNCTION: RALLYTROPHY 0x4ba9d0
int ViewFrustum::TestBounds(const SceneBounds* b)
{
    const float* bf = (const float*)b;
    if (b->flags & 1) {
        FrVec dv = {b->c.x, b->c.y, b->c.z};
        const float* cam = camera;
        dv.x = dv.x - cam[12];
        dv.y = dv.y - cam[13];
        dv.z = dv.z - cam[14];
        float d2 = dv.z * dv.z + dv.y * dv.y + dv.x * dv.x;
        float d2b = b->d * b->d;
        if (*(int*)&d2 < *(int*)&d2b)
            return 1;
        float r = radius + b->d;
        r = r * r;
        if (*(int*)&d2 > *(int*)&r)
            return 0;
        float f = dv.z * cam[10] + dv.y * cam[9] + dv.x * cam[8];
        if (f < nearD - b->d)
            return 0;
        float fs = farD + b->d;
        if (*(int*)&f > *(int*)&fs)
            return 0;
        int i = 0;
        const float* p = &tplanes[8] + 1;
        for (; i < 4; i++, p += 4) {
            float t = p[-1] * b->c.x;
            t = p[1] * b->c.z + t;
            float y = b->c.y;
            if (t + y * p[0] + b->d < p[2])
                return 0;
        }
        return 1;
    }
    if (b->flags & 2) {
        volatile float* vb = (volatile float*)bf;
        int i = 0;
        const int* e = (const int*)((const char*)this + 0xe8);
        const float* p = (const float*)((const char*)this + 100);
        for (; i < 6; i++, e++, p += 4) {
            float a = vb[e[-6]]; float c = vb[e[0]]; float d = vb[e[6]];
            float v = (d * p[1] + a * p[-1]) + c * p[0] - p[2];
            if (Negative(v))
                return 0;
        }
    }
    return 1;
}

static inline float PlaneDot(float a, float b, float c, const float* p)
{
    return a * p[-1] + c * p[1] + b * p[0];
}

// FUNCTION: RALLYTROPHY 0x4bab80
int ViewFrustum::TestBoundsB(const SceneBounds* b)
{
    const float* bf = (const float*)b;
    if (b->flags & 2) {
        int i = 0;
        const int* e = (const int*)((const char*)this + 0xe8);
        const float* p = (const float*)((const char*)this + 100);
        volatile float* vb = (volatile float*)bf;
        for (; i < 6; i++, e++, p += 4) {
            float a = vb[e[-6]]; float c = vb[e[0]]; float d = vb[e[6]];
            float v = (d * p[1] + a * p[-1]) + c * p[0] - p[2];
            if (*(unsigned*)&v & 0x80000000)
                return 0;
        }
        return 1;
    }
    if (b->flags & 1) {
        FrVec dv = {b->c.x, b->c.y, b->c.z};
        const float* cam = camera;
        dv.x = dv.x - cam[12];
        dv.y = dv.y - cam[13];
        dv.z = dv.z - cam[14];
        float d2 = dv.x * dv.x + dv.y * dv.y + dv.z * dv.z;
        float d2b = b->d * b->d;
        if (*(int*)&d2 < *(int*)&d2b)
            return 1;
        float r = radius + b->d;
        r = r * r;
        if (*(int*)&d2 > *(int*)&r)
            return 0;
        float f = dv.z * cam[10] + dv.y * cam[9] + dv.x * cam[8];
        if (f < nearD - b->d)
            return 0;
        float fs = farD + b->d;
        if (*(int*)&f > *(int*)&fs)
            return 0;
        int i = 0;
        const float* p = &tplanes[8] + 1;
        for (; i < 4; i++, p += 4) {
            { float t = b->c.z * p[1]; t = b->c.x * p[-1] + t; if (t + b->c.y * p[0] + b->d < p[2]) return 0; }
        }
    }
    return 1;
}

// FUNCTION: RALLYTROPHY 0x4bad30
int ViewFrustum::TestSphereMargin(const SceneBounds* b, const float* m, float margin)
{
    if (b->flags & 1) {
        float rr = margin + b->d;
        FrVec pt = {b->c.x, b->c.y, b->c.z};
        XformSelf(&pt.x, &pt.x, m);
        const float* cam = camera;
        FrVec dv = pt - *(const FrVec*)(cam + 12);
        float d2 = dv.x * dv.x + dv.z * dv.z + dv.y * dv.y;
        if (d2 < rr * rr) return 1;
        {
            float r = rr + radius;
            if (d2 > r * r)
                return 0;
            float f = dv.x * cam[8] + dv.z * cam[10] + dv.y * cam[9];
            if (f < nearD - rr)
                return 0;
            if (f > rr + farD)
                return 0;
            int i = 0;
            const float* p = &tplanes[8] + 1;
            for (; i < 4; i++, p += 4) {
                if (pt.y * p[0] + pt.x * p[-1] + pt.z * p[1] + rr < p[2])
                    return 0;
            }
        }
    }
    return 1;
}

// Compiler-generated $E initialiser and atexit registration of this global.
// File-statics of the TU (only 0x4ba440-0x4bbdef reference 0x581de8..0x581e28).
static SegmentInfoGlobal DAT_00581de8;
static float DAT_00581e20;
static int DAT_00581e24, DAT_00581e28;

// FUNCTION: RALLYTROPHY 0x4bb230
// SYMBOL: _$E15
void Anchor4bb230();

// FUNCTION: RALLYTROPHY 0x4bb240
// SYMBOL: _$E17
void Anchor4bb240();

// ---- former unk_4bb260.cpp ----
// Sky ray tracing (cdecl), 0x4bb260-0x4bbdef (bb3a0 lives elsewhere). Map: analysis/range-4b7a40.md.
// unk_481390.h carries a partial view of the draw context under the same name; keep it out of the way.
#define DrawContext SessionDrawContextView
#define DAT_00581de4 SessionDAT_00581de4
#include "unk_481390.h"
#undef DrawContext
#undef DAT_00581de4
#include "unk_4ba440.h"
#include "unk_4bb260.h"
#include "unk_4b7a40.h"
#include "unk_4bb3a0.h"

extern float DAT_004e1348, DAT_004e134c, DAT_004e138c, DAT_004e1ff4, DAT_004e2058;
void FUN_004b3470(float* a, float* b, float* c, float* p, Vec3Slot* out); // 0x4b3470

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

// FUNCTION: RALLYTROPHY 0x4bb260
// Traces the segment from -> to against every flagged node of the scene tree (depth-first over firstChild/next);
// returns the nearest hit fraction left in DAT_00581e20, or 1.0 as soon as a node reports no closer hit.
float TraceRay(DrawContext* world, const float* from, const float* to)
{
    DAT_00581de8.a[0] = from[0];
    DAT_00581de8.a[1] = from[1];
    DAT_00581de8.a[2] = from[2];
    DAT_00581de8.b[0] = to[0];
    DAT_00581de8.b[1] = to[1];
    DAT_00581de8.b[2] = to[2];
    DAT_00581de8.Update();
    DAT_00581e24 = 0;
    DAT_00581e28 = 2;
    DAT_00581e20 = 0;
    for (int i = 0; i < world->roots.m_count; i++) {
        SceneNode* node = world->roots.m_data[i];
        SceneNode* stack[128];
        int depth = 0;
        SceneNode** sp = 0;
        if (node)
            sp = stack;
        while (node) {
            if (node->type == 1 && (node->boundsA.flags & 1)) {
                TraceNodeSweep((TraceNode*)node);
                if (!(DAT_00581e20 < 1.0f))
                    return 1.0f;
            }
            if (node->firstChild) {
                *sp = node;
                depth++;
                sp++;
                node = node->firstChild;
            } else {
                node = node->next;
                if (!node && depth != 0) {
                    depth--;
                    sp--;
                    node = (*sp)->next;
                }
            }
        }
    }
    return DAT_00581e20;
}

// FUNCTION: RALLYTROPHY 0x4bba10
// Nearest-texel lookup in the 1-bit shade map under the point (barycentric weights of the triangle).
int SkySampleBit(SkyTexOwner* t, const unsigned short* tri, int verts, float* point)
{
    SkyShadeMap* m;
    m = 0;
    if (t->obj != 0)
        m = t->obj->map;
    if (m == 0)
        return 1;
    float* a = (float*)(verts + tri[0] * 0x2c);
    float* b = (float*)(verts + tri[1] * 0x2c);
    float* c = (float*)(verts + tri[2] * 0x2c);
    Vec3Slot w;
    FUN_004b3470(a, b, c, point, &w);
    float fu = (w.x * a[7] + w.y * b[7] + w.z * c[7]) * m->width;
    float fv = (w.x * a[8] + w.y * b[8] + w.z * c[8]) * m->height;
    int u = (m->width - 1) & RoundF(fu);
    int v = (m->height - 1) & RoundF(fv);
    return (m->bits[v * m->pitch + (u >> 3)] & (1 << (u & 7))) != 0;
}

// FUNCTION: RALLYTROPHY 0x4bbb30
// Bilinear filter of the 1-bit shade map: the four corner texels weight (1-fx)(1-fy), fx(1-fy), (1-fx)fy, fx*fy.
// Why it matches: the tests read m->bits directly; with the p0/p1/b0/b1 locals VC6 held pitch in a register, spilled r0 and gave r1 eax.
// History: analysis/history/unk_4bb260.md
float SkySampleBilinear(SkyTexOwner* t, const unsigned short* tri, int verts, float* point)
{
    SkyShadeMap* m;
    m = 0;
    if (t->obj != 0)
        m = t->obj->map;
    if (m == 0)
        return DAT_004e1348;
    {
        float* a = (float*)(verts + tri[0] * 0x2c);
        float* b = (float*)(verts + tri[1] * 0x2c);
        float* c = (float*)(verts + tri[2] * 0x2c);
        Vec3Slot w;
        FUN_004b3470(a, b, c, point, &w);
        float fu = (w.x * a[7] + w.y * b[7] + w.z * c[7]) * (float)m->width - 0.5f;
        float fv = (w.x * a[8] + w.y * b[8] + w.z * c[8]) * (float)m->height - 0.5f;
        if (t->flags & 4) {
            if (fu < DAT_004e134c)
                fu = DAT_004e134c;
            else {
                float lim = (float)(m->width - 1);
                if (!(fu < lim))
                    fu = lim;
            }
        }
        if (t->flags & 8) {
            if (fv < DAT_004e134c)
                fv = 0.0f;
            else {
                float lim = (float)(m->height - 1);
                if (!(fv < lim))
                    fv = lim;
            }
        }
        unsigned iu = ((m->width * 0x10000 - 1U) | 0xffff) & RoundF(65536.0f * fu);
        unsigned iv = ((m->height * 0x10000 - 1U) | 0xffff) & RoundF(65536.0f * fv);
        unsigned col0 = iu >> 16;
        unsigned u1 = (m->width - 1U) & (col0 + 1);
        unsigned row0 = iv >> 16;
        float fx = (float)(iu & 0xffff) * 0.0000152587890625f;
        float fy = (float)(iv & 0xffff) * 0.0000152587890625f;
        int r0 = m->pitch * row0;
        double acc = DAT_004e134c;
        int r1 = ((m->height - 1U) & (row0 + 1)) * m->pitch;
        if (m->bits[r0 + (col0 >> 3)] & (1 << (col0 & 7)))
            acc = (DAT_004e1348 - (double)fx) * (DAT_004e1348 - (double)fy);
        if (m->bits[r0 + (u1 >> 3)] & (1 << (u1 & 7)))
            acc = (DAT_004e1348 - (double)fy) * (double)fx + acc;
        if (m->bits[r1 + (col0 >> 3)] & (1 << (col0 & 7)))
            acc = (DAT_004e1348 - (double)fx) * (double)fy + acc;
        if (m->bits[r1 + (u1 >> 3)] & (1 << (u1 & 7)))
            acc = (double)fy * (double)fx + acc;
        return (float)acc;
    }
}

// ---- former unk_4bb3a0.cpp ----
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
inline void TraceXform(float* o, const float* p, const float* m)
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
            TraceXform(loc.a, DAT_00581de8.a, m.m);
            TraceXform(loc.b, DAT_00581de8.b, m.m);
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
