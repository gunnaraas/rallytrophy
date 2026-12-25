// 2026-12-14 (TU split, iteration 172): the merged unk_4ba440.cpp held five original TUs, cut at the ctype<wchar_t>::id pairs 0x4ba5c0, 0x4baf10,
// 0x4bb100, 0x4bb140 (tools/tu/boundary_map.py). This file: 0x4ba5f0..0x4bad30 (pair 0x4baf10): the ShadowObject destructor (COMDAT-able virtual dtor, linker-placed here) and the view frustum.
// Formerly src/unk_4ba5f0.cpp.
#include <string>
#include "light.h"
#include "view_frustum.h"
#include "rallytrophy.h"
#include <math.h>
#include <string.h>

#include "frustum_x87.h"

// 2026-12-24 (iteration 348): 0x4ba5f0 and 0x4ba600, the destructors of the lights, belong to light.cpp. Previous lines: commit 136fa465.

// LEAD (2026-12-25, iteration 355): as a Vec3 with its own Length() ViewFrustum::Init is 15 of 523 bytes off (the order of the sum).
struct FrW { float x, y, z; FrW(float a, float b, float c) { x = a; y = b; z = c; }
    void operator*=(float s) { x *= s; y *= s; z *= s; }
    float Len() { float l = y * y + z * z; return l + x * x; } };

// FUNCTION: RALLYTROPHY 0x4ba620
// FrW (ctor z=1.0f, inline operator*=, Len() = y*y + z*z, then + x*x), then f = sqrt(w.Len()); radius = f.
// History: analysis/history/light.md
// 2026-12-20 (iteration 283): the planes are FrustumPlane (normal, d) and the device the RenderDevice (SetupFrustum 0xd0, GetMatrixB 0xe8).
// Old lines (6fad110):
#if 0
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
#endif
void ViewFrustum::Init(RenderDevice* device)
{
    // fakematch: 2026-12-25 (iteration 361, untagged until now): a second name for this, used for the camera only; without it 525 bytes instead of 523.
    ViewFrustum* self = this;
    device->SetupFrustum(this);
    camera = device->GetCameraToWorldMatrix();
    for (int i = 0; i < 6; i++) {
        Vec3 t = planes[i].normal * planes[i].d;
        XformSelf(&t.x, &t.x, self->camera);
        // 2026-12-25 (iteration 361): an unused local is gone, same bytes. Previous lines: commit a957b479.
        FrustumPlane* T = &worldPlanes[i];
        Rot(&worldPlanes[i].normal.x, &planes[i].normal.x, self->camera);
        float q = t.y * T->normal.y;
        q = t.z * T->normal.z + q;
        q = t.x * T->normal.x + q;
        T->d = q;
        if (T->normal.x < 0.0f) cornerIndex[i] = 0; else cornerIndex[i] = 3;
        if (T->normal.y < 0.0f) cornerIndex[i+6] = 1; else cornerIndex[i+6] = 4;
        if (T->normal.z < 0.0f) cornerIndex[i+12] = 2; else cornerIndex[i+12] = 5;
    }
    farD = -planes[1].d;
    nearD = planes[0].d;
    FrW w(planes[2].normal.z, planes[4].normal.z, 1.0f);
    float f = farD;
    w *= f;
    f = (float)sqrt(w.Len());
    radius = f;
}

// A vector with an empty destructor and the out-of-line operator- (0x414330): the live copy gives the original its EH frame.
// 2026-12-25 (iteration 355): FrVec was the Vec3. Previous lines: commit de751bd2.
// 2026-12-15 (iteration 230): FrVec::operator- retired (it was 0x414330, Vec3::operator-); TestSphereMargin uses `Vec3 pt(b->c); ... Vec3 dv = pt - *(const Vec3*)(cam + 12);`, exact (a three-float Vec3 constructor for pt is 19 bytes off). Old line:
#if 0
struct FrVec { float x, y, z; ~FrVec() {} FrVec operator-(const FrVec& o) const; };
#endif

// FUNCTION: RALLYTROPHY 0x4ba830
int ViewFrustum::TestSphere(const SceneBounds* b, const float* m)
{
    if (b->flags & 1) {
        Vec3 pt;
        Xform(&pt.x, &b->center.x, m);
        const float* cam = camera;
        Vec3 dv; dv.x = pt.x - cam[12]; dv.y = pt.y - cam[13]; dv.z = pt.z - cam[14];
        float d2 = dv.z * dv.z + dv.y * dv.y + dv.x * dv.x;
        if (d2 < b->radius * b->radius)
            return 1;
        float r = radius + b->radius;
        if (d2 > r * r)
            return 0;
        float f = dv.z * cam[10] + dv.y * cam[9] + dv.x * cam[8];
        if (f < nearD - b->radius)
            return 0;
        float fs = farD + b->radius;
        if (*(int*)&f > *(int*)&fs)
            return 0;
        int i = 0;
        // 2026-12-20 (iteration 283): typed planes (previous line `const float* p = &tplanes[8] + 1;`: commit 6fad110).
        const float* p = &worldPlanes[2].normal.y;
        for (; i < 4; i++, p += 4) {
            if (pt.z * p[1] + pt.x * p[-1] + pt.y * p[0] + b->radius < p[2])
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
        Vec3 dv(b->center);
        const float* cam = camera;
        dv.x = dv.x - cam[12];
        dv.y = dv.y - cam[13];
        dv.z = dv.z - cam[14];
        float d2 = dv.z * dv.z + dv.y * dv.y + dv.x * dv.x;
        float d2b = b->radius * b->radius;
        if (*(int*)&d2 < *(int*)&d2b)
            return 1;
        float r = radius + b->radius;
        r = r * r;
        if (*(int*)&d2 > *(int*)&r)
            return 0;
        float f = dv.z * cam[10] + dv.y * cam[9] + dv.x * cam[8];
        if (f < nearD - b->radius)
            return 0;
        float fs = farD + b->radius;
        if (*(int*)&f > *(int*)&fs)
            return 0;
        int i = 0;
        // 2026-12-20 (iteration 283): typed planes (previous line `const float* p = &tplanes[8] + 1;`: commit 6fad110).
        const float* p = &worldPlanes[2].normal.y;
        for (; i < 4; i++, p += 4) {
            float t = p[-1] * b->center.x;
            t = p[1] * b->center.z + t;
            float y = b->center.y;
            if (t + y * p[0] + b->radius < p[2])
                return 0;
        }
        return 1;
    }
    if (b->flags & 2) {
        int i = 0;
        // 2026-12-20 (iteration 283): typed planes (previous line `const int* e = (const int*)((const char*)this + 0xe8);`: commit 6fad110).
        const int* e = &cornerIndex[6];
        // 2026-12-20 (iteration 283): typed planes (previous line `const float* p = (const float*)((const char*)this + 100);`: commit 6fad110).
        const float* p = &worldPlanes[0].normal.y;
        for (; i < 6; i++, e++, p += 4) {
            // 2026-12-24 (iteration 341): the box corner farthest along the plane's normal (was three volatile reads). Previous lines: commit a8c87605.
            Vec3 corner;
            corner.x = bf[e[-6]];
            corner.y = bf[e[0]];
            corner.z = bf[e[6]];
            float v = (corner.z * p[1] + corner.x * p[-1]) + corner.y * p[0] - p[2];
            if (Negative(v))
                return 0;
        }
    }
    return 1;
}

// 2026-12-25 (iteration 361): PlaneDot is gone, nothing called it (same bytes). Previous lines: commit a957b479.

// FUNCTION: RALLYTROPHY 0x4bab80
int ViewFrustum::TestTreeBounds(const SceneBounds* b)
{
    const float* bf = (const float*)b;
    if (b->flags & 2) {
        int i = 0;
        // 2026-12-20 (iteration 283): typed planes (previous line `const int* e = (const int*)((const char*)this + 0xe8);`: commit 6fad110).
        const int* e = &cornerIndex[6];
        // 2026-12-20 (iteration 283): typed planes (previous line `const float* p = (const float*)((const char*)this + 100);`: commit 6fad110).
        const float* p = &worldPlanes[0].normal.y;
        for (; i < 6; i++, e++, p += 4) {
            // 2026-12-24 (iteration 341): the box corner farthest along the plane's normal (was three volatile reads). Previous lines: commit a8c87605.
            Vec3 corner;
            corner.x = bf[e[-6]];
            corner.y = bf[e[0]];
            corner.z = bf[e[6]];
            float v = (corner.z * p[1] + corner.x * p[-1]) + corner.y * p[0] - p[2];
            if (*(unsigned*)&v & 0x80000000)
                return 0;
        }
        return 1;
    }
    if (b->flags & 1) {
        Vec3 dv(b->center);
        const float* cam = camera;
        dv.x = dv.x - cam[12];
        dv.y = dv.y - cam[13];
        dv.z = dv.z - cam[14];
        float d2 = dv.x * dv.x + dv.y * dv.y + dv.z * dv.z;
        float d2b = b->radius * b->radius;
        if (*(int*)&d2 < *(int*)&d2b)
            return 1;
        float r = radius + b->radius;
        r = r * r;
        if (*(int*)&d2 > *(int*)&r)
            return 0;
        float f = dv.z * cam[10] + dv.y * cam[9] + dv.x * cam[8];
        if (f < nearD - b->radius)
            return 0;
        float fs = farD + b->radius;
        if (*(int*)&f > *(int*)&fs)
            return 0;
        int i = 0;
        // 2026-12-20 (iteration 283): typed planes (previous line `const float* p = &tplanes[8] + 1;`: commit 6fad110).
        const float* p = &worldPlanes[2].normal.y;
        for (; i < 4; i++, p += 4) {
            { float t = b->center.z * p[1]; t = b->center.x * p[-1] + t; if (t + b->center.y * p[0] + b->radius < p[2]) return 0; }
        }
    }
    return 1;
}

// FUNCTION: RALLYTROPHY 0x4bad30
// 2026-12-20 (iteration 282): the `*(const Vec3*)(cam + 12)` row is left: cam is the frustum's camera matrix from the device
// (FrustumDevice::GetCameraMatrix, slot 0xe8 = RenderDevice::GetMatrixB, `const float*` in rallytrophy.h; its owner is not decompiled),
// not a SceneTransform member, so SceneTransform::Row would need a float* -> SceneTransform* cast. Retype camera only with evidence of the
// device's matrix type (the Vec3::operator- 0x414330 call taking cam + 0x30 by reference says the row is a Vec3-like object).
int ViewFrustum::TestSphereMargin(const SceneBounds* b, const float* m, float margin)
{
    if (b->flags & 1) {
        float rr = margin + b->radius;
        Vec3 pt(b->center);
        XformSelf(&pt.x, &pt.x, m);
        const float* cam = camera;
        Vec3 dv = pt - *(const Vec3*)(cam + 12);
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
            // 2026-12-20 (iteration 283): typed planes (previous line `const float* p = &tplanes[8] + 1;`: commit 6fad110).
            const float* p = &worldPlanes[2].normal.y;
            for (; i < 4; i++, p += 4) {
                if (pt.y * p[0] + pt.x * p[-1] + pt.z * p[1] + rr < p[2])
                    return 0;
            }
        }
    }
    return 1;
}

