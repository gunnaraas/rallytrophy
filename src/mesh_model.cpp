// MeshModel (0x4b8640..0x4b9af0): the meshes of a model, its collision triangles and the deformation of the car bodies.
// Map: analysis/range-4b7a40.md. IntVec::Resize 0x4b83a0 in front is a vector<int>::resize instance (COMDAT) of the TU before
// (0x4b79f1..0x4b85b0, pair 0x4b8590).
#include "int_vec.h"
#include <string.h>
#include <string>
#include <math.h>
#include <stdexcept>
#include "mesh_model.h"
#include "fpu_control.h"
#include "debug_log.h"

// FUNCTION: RALLYTROPHY 0x4b83a0
void IntVec::Resize(unsigned int n, const int& x)
{
    if (size() < n)
        insert(end(), n - size(), x);
    else if (n < size())
        erase(begin() + n, end());
}

// FUNCTION: RALLYTROPHY 0x4b8640
// History: analysis/history/unk_4b83a0.md
MeshModel::MeshModel()
{
    triangleCount = 0;
    vertexCount = 0;
    dirtyCount = 0;
    vertices = 0;
    triangles = 0;
}

// FUNCTION: RALLYTROPHY 0x4b8680
// SYMBOL: ??4MeshModel@@QAEXABU0@@Z
// Deep copy of the meshes and triangles. As in the original the deformation sets are copied but never stored in `deform`:
// they leak, and the copy has no deformation. Without triangles and points `vertices` and `triangles` stay the freed pointers.
// History: analysis/history/unk_4b83a0.md
void MeshModel::operator=(const MeshModel& o)
{
    int i;
    if (vertices) {
        delete[] vertices;
    }
    delete triangles;
    for (i = 0; (unsigned)i < chunks.size(); i++)
        delete chunks[i];
    for (i = 0; (unsigned)i < deform.size(); i++) {
        delete[] deform[i]->verts;
        delete deform[i];
    }
    deform.resize(0);
    chunks.resize(0);
    for (i = 0; (unsigned)i < o.chunks.size(); i++)
        {
        chunks.push_back(new MeshChunk(*o.chunks[i]));
    }
    bounds = o.bounds;
    vertexCount = o.vertexCount;
    triangleCount = o.triangleCount;
    if (vertexCount != 0 || triangleCount != 0) {
        // The counts are read from o.
        vertices = new Vec3[o.vertexCount];
        triangles = new ColSrcTri[o.triangleCount];
        memcpy(vertices, o.vertices, vertexCount * sizeof(Vec3));
        memcpy(triangles, o.triangles, triangleCount * sizeof(ColSrcTri));
    }
    for (i = 0; (unsigned)i < o.deform.size(); i++) {
        DeformList* os = o.deform[i];
        DeformList* s = new DeformList;
        s->count = os->count;
        s->dirty = os->dirty;
        s->verts = new DeformVertex[s->count];
        memcpy(s->verts, os->verts, s->count * sizeof(DeformVertex));
    }
    LinkDeformVertices();
}

// FUNCTION: RALLYTROPHY 0x4b89f0
MeshModel::~MeshModel()
{
    unsigned i;
    for (i = 0; (unsigned)i < chunks.size(); i++)
        delete chunks[i];
    for (i = 0; (unsigned)i < deform.size(); i++) {
        delete[] deform[i]->verts;
        delete deform[i];
    }
    delete[] vertices;
    delete triangles;
}



extern unsigned int g_reciprocalSqrtTable[4096];  // 0x573bc0

// LEAD (2026-12-25, iteration 350): Find and Push take a const Vec3&: every caller (src/car.cpp, src/car_damage.cpp) passes the x of a Vec3.

// FUNCTION: RALLYTROPHY 0x4b8b10
// Axis-aligned bounds (bounds.min, bounds.max) of all chunk vertices.
// The Vec3 min/max locals with whole-point stores (min = minP, max = maxP) give the original's extra frame slot and fstp order.
void MeshModel::ComputeBounds()
{
    Vec3 minP(1000000.0f,1000000.0f,1000000.0f);
    Vec3 maxP(-1000000.0f,-1000000.0f,-1000000.0f);
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* c = chunks[i];
        SceneVertex* v = c->vertices;
        for (int n = c->vertexCount; n > 0; n--, v++) {
            if (v->position.x < minP.x)
                minP.x = v->position.x;
            if (v->position.x > maxP.x)
                maxP.x = v->position.x;
            if (v->position.y < minP.y)
                minP.y = v->position.y;
            if (v->position.y > maxP.y)
                maxP.y = v->position.y;
            if (v->position.z < minP.z)
                minP.z = v->position.z;
            if (v->position.z > maxP.z)
                maxP.z = v->position.z;
        }
    }
    bounds.min = minP;
    bounds.max = maxP;
}

// FUNCTION: RALLYTROPHY 0x4b8c30
// Axis-aligned bounds, radius around the origin and the bounding sphere of all chunk vertices.
// The control word is an unsigned short (16-bit return, local and parameter); any int in the chain breaks the match.
// History: analysis/history/mesh_model.md
void MeshModel::ComputeBoundsAndSphere()
{
    unsigned short controlWord = GetFpuControlWord();
    Vec3 minP(1000000000000.0f, 1000000000000.0f, 1000000000000.0f);
    Vec3 maxP(-1000000000000.0f, -1000000000000.0f, -1000000000000.0f);
    float maxDistSq = 0;
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* c = chunks[i];
        SceneVertex* v = c->vertices;
        for (int n = c->vertexCount; n > 0; n--, v++) {
            if (v->position.x < minP.x)
                minP.x = v->position.x;
            else if (v->position.x > maxP.x)
                maxP.x = v->position.x;
            if (v->position.y < minP.y)
                minP.y = v->position.y;
            else if (v->position.y > maxP.y)
                maxP.y = v->position.y;
            if (v->position.z < minP.z)
                minP.z = v->position.z;
            else if (v->position.z > maxP.z)
                maxP.z = v->position.z;
            float distSq = v->position.x * v->position.x + v->position.y * v->position.y + v->position.z * v->position.z;
            if (distSq > maxDistSq)
                maxDistSq = distSq;
        }
    }
    bounds.min = minP;
    bounds.max.x = maxP.x;
    bounds.max.y = maxP.y;
    bounds.originRadius = (float)sqrt(maxDistSq);
    bounds.max.z = maxP.z;
    SceneSphere sphere;
    sphere.ResetPoints();
    for (unsigned j = 0; j < chunks.size(); j++) {
        MeshChunk* c = chunks[j];
        sphere.AppendVertices(c->vertices, c->vertexCount, 0);
    }
    sphere.Build();
    bounds.SetSphere(sphere.center, sphere.radius);
    SetFpuControlWord(controlWord);
}

// FUNCTION: RALLYTROPHY 0x4b8e50
void MeshModel::Translate(const Vec3& d)
{
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* c = chunks[i];
        SceneVertex* v = c->vertices;
        for (int n = c->vertexCount; n > 0; n--, v++) {
            v->position += d;
        }
    }
    Vec3* p = vertices;
    for (int n = vertexCount; n > 0; n--, p++) {
        *p += d;
    }
}

// FUNCTION: RALLYTROPHY 0x4b8ee0
void MeshModel::Scale(const Vec3& s)
{
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* c = chunks[i];
        SceneVertex* v = c->vertices;
        for (int n = c->vertexCount; n > 0; n--, v++) {
            v->position.x *= s.x;
            v->position.y *= s.y;
            v->position.z *= s.z;
        }
    }
    Vec3* p = vertices;
    for (int n = vertexCount; n > 0; n--, p++) {
        p->x *= s.x;
        p->y *= s.y;
        p->z *= s.z;
    }
}

// Hand-written x87 blocks (inline assembler in the original; the pointers live in stack locals).
// Point times a 4x4 row-vector matrix, translation in row 3.
inline void Xform(float* p, const float* m)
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

// FUNCTION: RALLYTROPHY 0x4b8f70
void MeshModel::Transform(const SceneTransform& m)
{
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* c = chunks[i];
        SceneVertex* p = c->vertices;
        int n = 0;
        if (c->vertexCount > 0) {
            do {
                Xform(&p->position.x, m.m);
                n++;
                p++;
            } while (n < (int)c->vertexCount);
        }
    }
    Vec3* p = vertices;
    for (int k = 0; k < vertexCount; k++, p++) Xform(&p->x, m.m);
}

// FUNCTION: RALLYTROPHY 0x4b90b0
// As Transform for the normals, the translation row included: the caller passes a matrix without one.
void MeshModel::TransformNormals(const SceneTransform& m)
{
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* c = chunks[i];
        SceneVertex* v = c->vertices;
        int n = 0;
        if (c->vertexCount > 0) {
            do {
                Xform(&v->normal.x, m.m);
                n++;
                v++;
            } while (n < (int)c->vertexCount);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4b9170
// Points every deform vertex at its vertex in the chunk of the same index.
void MeshModel::LinkDeformVertices()
{
    for (unsigned i = 0; i < deform.size(); i++) {
        DeformList* l = deform[i];
        DeformVertex* d = l->verts;
        SceneVertex* v = chunks[i]->vertices;
        for (int n = l->count; n > 0; n--, d++, v++) d->vertex = v;
    }
}

// FUNCTION: RALLYTROPHY 0x4b91c0
// Makes `other` (the damaged model, with the same chunks and vertex counts) the target of the deformation: every vertex gets
// a DeformVertex with both positions and normals and weight 0. In the flags of the deformation 1 means up to date and
// 0 means "to be computed by Refresh".
// The first throw's string copy stays out of line and the second expands (by the inline budget alone); d is read before sa/sb;
// the loop counter is incremented last in the for-increment list.
// History: analysis/history/mesh_model.md
void MeshModel::SetDeformSource(MeshModel* other)
{
    if (!other) return;
    unsigned mine = chunks.size();
    unsigned theirs = other->chunks.size();
    if (mine != theirs) throw std::runtime_error(std::string("deformation and visual model batch size doesn't match"));
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* a = chunks[i];
        MeshChunk* b = other->chunks[i];
        if (a->vertexCount != b->vertexCount) throw std::runtime_error(std::string("deformation model has invalid vertex count"));
        DeformList* l = new DeformList;
        l->count = a->vertexCount;
        l->dirty = 1;
        l->verts = new DeformVertex[l->count];
        DeformVertex* d = l->verts;
        SceneVertex* sa = a->vertices;
        SceneVertex* sb = b->vertices;
        deform.push_back(l);
        for (int n = 0; n < l->count; d++, sa++, sb++, n++) {
            d->dirty = 1;
            d->weight = 0;
            d->vertex = (SceneVertex*)sa;
            d->position = sa->position;
            d->deformedPosition = sb->position;
            d->normal = *(Vec3*)((float*)sa + 3);
            d->deformedNormal = *(Vec3*)((float*)sb + 3);
        }
    }
    dirtyCount = 0;
}


















// FUNCTION: RALLYTROPHY 0x4b9530
// Restores every deform vertex to its undamaged position and normal and clears the weights.
void MeshModel::Repair()
{
    for (unsigned i = 0; i < deform.size(); i++) {
        DeformVertex* d = deform[i]->verts;
        for (unsigned n = deform[i]->count; n != 0; n--, d++) {
            d->dirty = 1;
            d->weight = 0;
            d->vertex->position = d->position;
            d->vertex->normal = d->normal;
        }
    }
    dirtyCount = 0;
}

// FUNCTION: RALLYTROPHY 0x4b95b0
// Moves the vertices whose weight changed: position and normal are mixed from the undamaged and the damaged ones by the weight, and
// the normal gets length 1 again with the table of reciprocal square roots.
// Independent deform[i] reads defer the slot LEA until after the dirty test; the Vec3 operators with `normal *= inv` give the
// original x87 load order.
// History: analysis/history/mesh_model.md
void MeshModel::Refresh()
{
    if (dirtyCount == 0) return;
    for (unsigned i = 0; i < deform.size(); i++) {
        DeformList* l = deform[i];
        if (l->dirty == 0) {
            deform[i]->dirty = 1;
            DeformVertex* d = deform[i]->verts;
            for (int n = deform[i]->count; n != 0; n--, d++) {
                if (d->dirty == 0) {
                    float w = d->weight;
                    float iw = 1.0f - w;
                    d->dirty = 1;
                    // Whole-vector operators, exact together with `normal *= inv`.
                    d->vertex->position = d->position * iw;
                    d->vertex->position += d->deformedPosition * w;
                    d->vertex->normal = d->normal * iw;
                    d->vertex->normal += d->deformedNormal * w;
                    float* nn = &d->vertex->position.x + 3; float q = nn[0] * nn[0] + nn[1] * nn[1] + nn[2] * nn[2];
                    int bits = *(int*)&q;
                    int r = g_reciprocalSqrtTable[(bits >> 12) & 0xfff] + 0x3f800000 + (-(int)((bits * 2 + 0x81000001U) & 0xfe000000) >> 2);
                    r &= 0x7fffffff;
                    float inv = *(float*)&r;
                    d->vertex->normal *= inv;
                }
            }
        }
    }
    dirtyCount = 0;
}

// FUNCTION: RALLYTROPHY 0x4b9790
// The weight of the deform vertex nearest to p (undamaged position), or 0 if none lies within 1000.
float* MeshModel::Find(const Vec3& p)
{
    float* best = 0;
    float bestD = 1e6f;
    for (unsigned i = 0; i < deform.size(); i++) {
        DeformVertex* d = deform[i]->verts;
        for (int n = deform[i]->count; n != 0; n--, d++) {
            Vec3 delta = d->position;
            delta -= p;
            float dd = delta.SquaredLength();
            if (*(int*)&dd < *(int*)&bestD) { bestD = dd; best = &d->weight; }
        }
    }
    return best;
}

// FUNCTION: RALLYTROPHY 0x4b9830
// Adds to the deform weights of all vertices within `outer` of p (up to 1): `strength` times a smoothstep that falls to 0 at
// `outer`. Inside `inner` the full strength was meant, but the test compares the bit pattern of the squared distance with innerSq as
// a number, so it is true for practically every distance above 0 and the smoothstep is used there too, with t above 1.
void MeshModel::Push(const Vec3& p, float strength, float inner, float outer)
{
    if (outer > 0.0001f) {
        float outerSq = outer * outer;
        float innerSq = inner * inner;
        float inv = 1.0f / (outerSq - innerSq);
        for (unsigned i = 0; i < deform.size(); i++) {
            DeformList* l = deform[i];
            DeformVertex* d = l->verts;
            for (int n = l->count; n != 0; n--, d++) {
                float one = 1.0f;
                if (*(int*)&d->weight < *(int*)&one) {
                    Vec3 delta = d->position;
                    delta -= p;
                    float dist2 = delta.SquaredLength();
                    if (*(int*)&dist2 < *(int*)&outerSq) {
                        float w = strength;
                        if (*(int*)&dist2 > innerSq) {
                            float t = (outerSq - dist2) * inv;
                            w = (3.0f - (t + t)) * t * t * strength;
                        }
                        if (*(unsigned int*)&w & 0x80000000)
                            w = 0;
                        w += d->weight;
                        if (*(int*)&w < 0)
                            w = 0.0f;
                        else if (*(int*)&w > 0x3f800000)
                            w = 1.0f;
                        d->weight = w;
                        d->dirty = 0;
                        l->dirty = 0;
                        dirtyCount++;
                    }
                }
            }
        }
    }
}
// FUNCTION: RALLYTROPHY 0x4b99c0
// Copies the weight of every deform vertex into a new array (see Load).
void MeshModel::Save(float** out, int* count)
{
    int total = 0;
    for (unsigned i = 0; i < deform.size(); i++)
        total += deform[i]->count;
    DEBUG_LOG("GetDeformationData: %i vertices", total);
    if (total != 0) {
        float* p = new float[total];
        *out = p;
        for (unsigned i = 0; i < deform.size(); i++) {
            DeformList* l = deform[i];
            DeformVertex* d = l->verts;
            for (int n = l->count; n > 0; n--, d++)
                *p++ = d->weight;
        }
    }
    *count = total;
}

// FUNCTION: RALLYTROPHY 0x4b9a60
// Sets the weights that Save stored, if their number fits, and deforms the model.
void MeshModel::Load(const float* src, int count)
{
    int total = 0;
    for (unsigned i = 0; i < deform.size(); i++) total += deform[i]->count;
    if (total != count) {
        DEBUG_LOG("Model::SetDeformationData() failed because vertex counts differ");
        return;
    }
    if (count != 0) {
        for (unsigned i = 0; i < deform.size(); i++) {
            DeformList* l = deform[i];
            DeformVertex* d = l->verts;
            l->dirty = 0;
            for (int n = l->count; n > 0; n--, d++) {
                d->weight = *src++;
                d->dirty = 0;
            }
        }
        dirtyCount = count;
        Refresh();
    }
}

// The linker folded this copy with the identical function of another class.
ChunkList::ChunkList() {} // 0x405580
