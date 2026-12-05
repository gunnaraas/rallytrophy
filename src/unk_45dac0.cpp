// Car::SunFactor (0x45dac0-0x45de8f, stub 0x45de60). Map: analysis/range-459890.md section 3.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_45dac0.h"

// The Car as SunFactor sees it: the body at +0x24 (second matrix at +0x60, reference point at +0xb8).
struct SunCar {
    BYTE unk0[0x24];
    BYTE* body;                        // 0x24
};

bool PointInTriangle(const Vec3* point, const SunTri* tri, const SunVertex* a, const SunVertex* b,
                     const SunVertex* c); // 0x4b3ee0
void BarycentricWeights(const SunVertex* a, const SunVertex* b, const SunVertex* c, const Vec3* point,
                        Vec3* weights); // 0x4b3470

// Transforms *point by *matrix (row vectors, translation at +0x30) into *result.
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

struct SunMeshV { BYTE unk0[0x30]; std::vector<SunPart*> parts; };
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
// Was: NONMATCHING, 102 of 921 bytes differing (cursor/index registers, cand and hit store order).
// One advancing triangle-record cursor for plane fields and nx, alongside the separately advancing tri pointer,
// cuts the differing-byte count from 468 to 403. A volatile WORD read assigned to int preserves the target's later
// count-load order and 32-bit decrement (422→403). The earlier 422-difference cursor-only variant was invalid
// because it passed a stale triangle pointer; this version keeps tri++.
// The sequential h assignments follow the target's x87 term order. Cursor/index registers, local homes, and
// vertex-index call setup still differ from the target.
// Tried 2026-10-30 night: nx via tri->nx and ny via tri->ny (not q[]) plus part/verts/tri/count load order took 101->52 insns; ~20 variants (all-tri fields, unsigned/nonvolatile count, decl order) no better; still differs in count/idx spill order and tri/cursor registers.
// Tried 2026-10-31: ny via q[-5] (original reads [edx-0x14]) and parts[i] re-read per field (original loads it twice) 52->50; ~25 more variants (field load order, nx via q[-6] wrong, split h terms, cand store order, unsigned/WORD count) no better; ~50 insns apart, permuter skipped.
// 2026-11-11: 514 -> 106 bytes, size now exact (921). mesh->parts is a std::vector (SunMeshV view): its operator[]
// gives the original's two consecutive loads of parts[i]; count as a plain int (no volatile WORD read); statement
// order count, vertices, indices, tri. Left (44 insns): the original keeps i in ebx through the inner loop and the
// record cursor in edx, here the cursor takes ebx. No gain: const/non-const operator[], rec[k]/idx[k*3] indexing
// (125 insns), all fields through tri (907 bytes), h forms, count types, declaration placement.
// 2026-11-16 (round 21): cand stored z, x, then y (y computed first) 44 -> 43 insns, 106 -> 105 bytes. No gain: ny via q[-5]
// (66 insns), cursor recomputed per iteration, q/tri/idx increment order, unsigned short/for(;;)/--n>0 count, eps hoisted,
// signed i, hit field-wise, cand = p.
// 2026-11-18: h as h = z*q[-4]; h += y*ny; h += x*nx (op= statements) 74 -> 72 raw, 921 bytes. No gain: ny via q[-5] (124, size changes), cand x/z-first or cand = p (76-114), cy after c, literal eps (174), while(n-- >1) (150).
// 2026-11-18 (agent): cand built x, z, then y as `cand.y = p.y; cand.y -= t;` 105 -> 102 bytes (921 exact). No gain: cand.y=(float)double (104), int-cast copies (106), y after c (102/106), ny via q[-5] alone or in a 64-subset plain-copy search of the h scalars (123+, outer registers swap), 22 permutations of the n/verts/idx/tri load statements (110+ or size change), q declared before n, for(;;) count.
// 2026-12-05 (rung 10): exact. The record cursor at +0x18 is VC6 strength reduction of indexed access (list[j].field),
// not a hand-walked float pointer; only tri (nx, the call, hitTri) walks. Its base offset is the second-earliest
// "last referenced" field, so cz as base means the sphere test read cx/cy/cz through one centre pointer in an inline
// helper (SphereHit). Also `Vec3 cand(p); cand.y -= t;`, hit = cand before hits++, `for (j = 0; j != n; ...)`.
// No gain on the way: all fields indexed with &list[j] for the call (944 bytes), (*tris)[i][j] (979), continue-style exits,
// helper taking the record or three float references (base stays +0x14).
float Car::SunFactor(void* models)
{
    SunModels* list = (SunModels*)models;
    Vec3 p;
    {
        BYTE* body = ((SunCar*)this)->body;
        const float* point;
        const float* matrix;
        float* result;
        matrix = (const float*)(body + 0x60);
        point = (const float*)(body + 0xb8);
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
            int n = ((SunMeshV*)mesh)->parts[i]->count;
            SunVertex* verts = ((SunMeshV*)mesh)->parts[i]->vertices;
            const unsigned short* idx = ((SunMeshV*)mesh)->parts[i]->indices;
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
                                    hit = cand;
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
