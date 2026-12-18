// Car::SunFactor (0x45dac0-0x45de8f, stub 0x45de60). Map: analysis/range-459890.md section 3.
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_45dac0.h"

// 2026-12-15 (iteration 211): the SunCar view is gone, Car::body is the CarBody (world matrix at +0x60, boxC at +0xb8).
#if 0
// The Car as SunFactor sees it: the body at +0x24 (second matrix at +0x60, reference point at +0xb8).
struct SunCar {
    BYTE unk0[0x24];
    BYTE* body;                        // 0x24
};
#endif

bool PointInTriangle(const Vec3* point, const SunTri* tri, const SunVertex* a, const SunVertex* b,
                     const SunVertex* c); // 0x4b3ee0
void BarycentricWeights(const SunVertex* a, const SunVertex* b, const SunVertex* c, const Vec3* point,
                        Vec3* weights); // 0x4b3470

// Transforms *point by *matrix (row vectors, translation at +0x30) into *result.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define SUN_TRANSFORM() \
    __asm mov ecx, point \
    __asm mov edx, matrix \
    __asm mov eax, result \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+16] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+20] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+24] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+32] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+36] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+40] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+48] \
    __asm fxch st(1) \
    __asm fadd dword ptr [edx+52] \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+56] \
    __asm fxch st(1) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+8] \
    __asm fstp dword ptr [eax+4]

// 2026-12-15 (iteration 224): SunMesh (include/unk_45dac0.h) holds the parts vector; this view of it is gone:
#if 0
struct SunMeshV { BYTE unk0[0x30]; std::vector<SunPart*> parts; };
#endif
// False when p is more than r below the centre c, or outside the vertical cylinder of radius r around it.
static inline bool SphereHit(const float* c, float r, const Vec3& p)
{
    if (c[1] - p.y > r) {
        return false;
    }
    float tx = p.x - c[0];
    float tz = p.z - c[2];
    return !(tx * tx + tz * tz > r * r);
}
// FUNCTION: RALLYTROPHY 0x45dac0
// The record cursor at +0x18 is VC6 strength reduction of list[j].field; only tri walks by hand.
// The sphere test reads cx/cy/cz through one centre pointer in inline SphereHit; `Vec3 cand(p); cand.y -= t;`.
// 2026-12-15 (iteration 224): hit is copied field-wise (fakematch, see the copy).
// History: analysis/history/unk_45dac0.md
// 2026-12-18 (iteration 266): the parameter is the DrawContext (RaceMode::DrawShadows -> Car::UpdateLighting); SunModels is its scene roots
// (0x124 / count 0x12c) as this function reads them. Old line:
#if 0
float Car::SunFactor(void* models)
#endif
// fakematch: 2026-12-18 (iteration 266): the SunModels / SunModel / SunMeshList views are kept: the body on the real classes (roots as
// ModelObject: type, SceneNode::flags, boundsA, meshes, triangleCache; MeshNode::chunks / MeshChunk, TriangleRecord, SceneVertex::green)
// computes the same and has the same instructions, but flips the reload order of the triangle index and the record cursor at the hit
// block's exit (4 bytes, with or without the field-wise hit copy). Bisected: the model reads alone (all three header tests needed through
// ModelObject) flip it, and the records + cache + mesh + loop reads together flip it; each of those four alone stays exact. No settling
// form found (declaration orders, unused locals, typedefs / prototypes before the function, hit / hitTri store orders). Holds Car::SunFactor 0x45dac0.
float Car::SunFactor(DrawContext* context)
{
    SunModels* list = (SunModels*)context;
    Vec3 p;
    {
        const float* point;
        const float* matrix;
        float* result;
        matrix = body->world.m;
        point = &body->boundsA.c.x;
        result = (float*)&p;
        SUN_TRANSFORM();
    }
    const SunTri* hitTri = 0;
    const SunVertex* hitA = 0;
    Vec3 hit;
    float best = 999999.0f;
    int hits = 0;
    const SunVertex* hitB;
    const SunVertex* hitC;
    for (int m = 0; m < list->count; m++) {
        SunModel* model = list->models[m];
        if (model->kind != 1 || !(model->flags & 4) || !(model->flagsCc & 1)) {
            continue;
        }
        std::vector<SunTri*>* tris = model->meshes.tris;
        SunMesh* mesh = model->meshes.At(0);
        if (!tris) {
            continue;
        }
        float dx = p.x - model->centreX;
        float dz = p.z - model->centreZ;
        float dist = dx * dx + dz * dz;
        float r = model->radius;
        float r2 = r * r;
        if (*(int*)&dist > *(int*)&r2) {
            continue;
        }
        for (unsigned i = 0; i < tris->size(); i++) {
            int n = mesh->parts[i]->count;
            SunVertex* verts = mesh->parts[i]->vertices;
            const unsigned short* idx = mesh->parts[i]->indices;
            SunTri* tri = (*tris)[i];
            if (!n) {
                continue;
            }
            float eps = 0.00001f;
            const SunTri* list = tri; // read by index; tri walks alongside for nx and the call
            for (int j = 0; j != n; j++, tri++, idx += 3) {
                if (*(int*)&list[j].ny >= *(int*)&eps) {
                    if (SphereHit(&list[j].cx, list[j].radius, p)) {
                        float h = p.z * list[j].nz;
                        h += p.y * list[j].ny;
                        h += p.x * tri->nx;
                        h = h - list[j].d;
                        if (!(*(unsigned*)&h & 0x80000000)) {
                            float t = h / list[j].ny;
                            if (!(t > best)) {
                                Vec3 cand(p);
                                cand.y -= t;
                                const SunVertex* c = &verts[idx[2]];
                                const SunVertex* b = &verts[idx[1]];
                                const SunVertex* a = &verts[idx[0]];
                                if (PointInTriangle(&cand, tri, a, b, c)) {
                                    best = t;
                                    hitTri = tri;
                                    hitA = a;
                                    hitB = b;
                                    hitC = c;
                                    // 2026-12-15 (iteration 224): fakematch: field-wise copy for `hit = cand` (Vec3's operator= is the
                                    // user-written field-wise one since Vec3 = ScenePoint; the inline call flips the edx/ebx reload
                                    // order at the block exit, 4 bytes). Holds Car::SunFactor 0x45dac0. Old line:
#if 0
                                    hit = cand;
#endif
                                    hit.x = cand.x;
                                    hit.y = cand.y;
                                    hit.z = cand.z;
                                    hits++;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    if (hitTri) {
        Vec3 w;
        BarycentricWeights(hitA, hitB, hitC, &hit, &w);
        return (hitA->shade * w.x + hitB->shade * w.y + hitC->shade * w.z) * (1.0f / 255.0f);
    }
    return 1.0f;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x45de60
// SYMBOL: _$E23
typedef void Generated_45de60();

// FUNCTION: RALLYTROPHY 0x45de80
// SYMBOL: _$E22
typedef void Generated_45de80();
