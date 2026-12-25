// 2026-12-14 (iteration 173): IntVec::Resize 0x4b83a0 is a vector<int>::resize instance (COMDAT) sitting in the previous TU's segment 0x4b79f1..0x4b85b0 (pair 0x4b8590); the SceneEntry code 0x4b8640.. is the TU of unk_4b8b10.cpp (pair 0x4b9af0); not split.
// Formerly src/unk_4b8b10.cpp.
// Scene entry (0x4b83a0-0x4b8b10).
#include "int_vec.h"
#include <string.h>
#include <string>
#include <math.h>
#include <stdexcept>
#include "mesh_model.h"
#include "fpu_control.h"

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

// 2026-12-24 (iteration 336): Resize0M / Resize0 were the std::vector::resize. Previous lines: commit f36ec135.
// FUNCTION: RALLYTROPHY 0x4b8680
// SYMBOL: ??4MeshModel@@QAEXABU0@@Z
// Deep-copy assignment; the original leaks the copied sets, then calls LinkDeformVertices 0x4b9170 and returns its
// eax.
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
        // 2026-12-25 (iteration 350): polys is a ColSrcTri array; the counts are read from o. Previous lines: commit 136fa465.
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


// 2026-12-24 (units): from here on the former src/unk_4b8b10.cpp, the same object of the original (no ctype guard between them).
// 2026-12-14 (iteration 173): this file is the MeshModel part of the 0x4b85b1..0x4b9b10 segment (pair 0x4b9af0), shared with SceneEntry of unk_4b83a0.cpp. ChunkList
// (0x4b9b20/0x4b9b50, after that pair) moved to unk_4b9b20.cpp.
// Mesh container / deformation model (0x4b8b10-0x4b9b50). Map: analysis/range-4b7a40.md
#if 0 // 2026-12-17 (iteration 262): DefStr is retired and nothing else here uses XStringRep (bytes unchanged without it)
#include "xstring_rep.h"         // 2026-12-17 (iteration 261): DefStr's shared std::string part
#endif

extern unsigned int g_reciprocalSqrtTable[4096];  // 0x573bc0

// 2026-12-25 (iteration 350): PointCopy is retired: the deltas of Find and Push are Vec3. Previous lines: commit 136fa465.
// LEAD (2026-12-25, iteration 350): Find and Push take a const Vec3&: every caller (src/car.cpp, src/car_damage.cpp) passes the x of a Vec3.

// FUNCTION: RALLYTROPHY 0x4b8b10
// ScenePoint min/max locals with whole-point stores (a = minP, b = maxP) reproduce the extra frame slot and the fstp order.
// Axis-aligned bounds (bounds.a = min, bounds.b = max) of all chunk vertices.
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
// original: FUN_004b8e50
void MeshModel::Translate(const float* d)
{
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* c = chunks[i];
        SceneVertex* v = c->vertices;
        for (int n = c->vertexCount; n > 0; n--, v++) {
            v->position.x = v->position.x + d[0];
            v->position.y = v->position.y + d[1];
            v->position.z = d[2] + v->position.z;
        }
    }
    float* p = &vertices->x;
    for (int n = vertexCount; n > 0; n--, p += 3) {
        p[0] = p[0] + d[0];
        p[1] = p[1] + d[1];
        p[2] = p[2] + d[2];
    }
}

// FUNCTION: RALLYTROPHY 0x4b8ee0
// original: FUN_004b8ee0
void MeshModel::Scale(const float* s)
{
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* c = chunks[i];
        SceneVertex* v = c->vertices;
        for (int n = c->vertexCount; n > 0; n--, v++) {
            v->position.x = v->position.x * s[0];
            v->position.y = v->position.y * s[1];
            v->position.z = s[2] * v->position.z;
        }
    }
    float* p = &vertices->x;
    for (int n = vertexCount; n > 0; n--, p += 3) {
        p[0] = p[0] * s[0];
        p[1] = p[1] * s[1];
        p[2] = p[2] * s[2];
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
// original: FUN_004b8f70
void MeshModel::Transform(const float* m)
{
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* c = chunks[i];
        SceneVertex* p = c->vertices;
        int n = 0;
        if (c->vertexCount > 0) {
            do {
                Xform((float*)p, m);
                n++;
                p++;
            } while (n < (int)c->vertexCount);
        }
    }
    float* p = &vertices->x;
    for (int k = 0; k < vertexCount; k++, p += 3) Xform(p, m);
}

// FUNCTION: RALLYTROPHY 0x4b90b0
// original: FUN_004b90b0 (the vector at vertex +0xc, same matrix math)
void MeshModel::TransformNormals(const float* m)
{
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* c = chunks[i];
        SceneVertex* v = c->vertices;
        int n = 0;
        if (c->vertexCount > 0) {
            do {
                Xform(&v->position.x + 3, m);
                n++;
                v++;
            } while (n < (int)c->vertexCount);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4b9170
// original: FUN_004b9170
void MeshModel::LinkDeformVertices()
{
    for (unsigned i = 0; i < deform.size(); i++) {
        DeformList* l = deform[i];
        DeformVertex* d = l->verts;
        SceneVertex* v = chunks[i]->vertices;
        for (int n = l->count; n > 0; n--, d++, v++) d->vertex = v;
    }
}

// 2026-12-24 (iteration 336): ChunkVec was the std::vector. Previous lines: commit f36ec135.

// 2026-12-24 (iteration 346): with MeshModel::chunks a real std::vector SetDeformSource needs no BudgetId call. Previous lines: commit 0a468f49.

// 2026-12-17 (iteration 262): DefStr retired: SetDeformSource's two messages are real std::string temporaries (the first one's
// assign stays out of line and the second expands _Grow / _Eos by the inline budget, as DefStr's two constructors modelled by hand).
// Old text:
#if 0
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-17 (iteration 261): the allocator/ptr/len/res members and the destructor's TidyIn are the shared XStringRep
// (include/xstring_rep.h); the destructor is <xstring>'s `~basic_string() {_Tidy(true); }` shape instead of the real
// destructor called through a cast.
#if 0 // 2026-12-17 (iteration 261): XStringRep base. Old lines:
struct DefStr {                            // std::string(const char*) as the original expands it: Tidy(false); assign(s, strlen(s))
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
#endif
struct DefStr : XStringRep {               // std::string(const char*) as the original expands it: Tidy(false); assign(s, strlen(s))
    void Tidy(bool built);                              // 0x402700
    void AssignCall(const char* s, unsigned int n);     // 0x404ba0
    bool Grow(unsigned int n, bool trim);               // 0x402980
    void Eos(unsigned int n);                           // 0x402960
#if 0 // 2026-12-17 (iteration 261): XStringRep base. Old line:
    DefStr(const char* s, char, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
#endif
    DefStr(const char* s, char, const std::allocator<char>& al = std::allocator<char>()) : XStringRep(al)
    {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
#if 0 // 2026-12-17 (iteration 261): XStringRep base, xstring's destructor shape. Old lines:
    DefStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); AssignCall(s, strlen(s)); }
    ~DefStr() { std::string* p = (std::string*)this; p->~basic_string(); }
#endif
    DefStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : XStringRep(al) { Tidy(false); AssignCall(s, strlen(s)); }
    ~DefStr() { TidyIn(true); }
};
#endif

// FUNCTION: RALLYTROPHY 0x4b91c0
// original: FUN_004b91c0
// The first throw's string copy stays out of line and the second expands (2026-12-24, iteration 346: by the inline budget alone, now that the chunks
// are a real std::vector; no BudgetId call); ScenePoint operator= copies for posA/posB/nrmA/nrmB; d read before sa/sb;
// loop counter incremented last in the for-increment list.
// History: analysis/history/mesh_model.md
void MeshModel::SetDeformSource(MeshModel* other)
{
    if (!other) return;
    unsigned mine = chunks.size();
    unsigned theirs = other->chunks.size();
    // 2026-12-17 (iteration 262): both messages are real std::string temporaries (were `*(std::string*)&DefStr(...)`, casts between
    // unrelated types; the second through DefStr's hand-expanded constructor): bytes unchanged. Old lines:
#if 0
    // 2026-12-24 (tools/linkcheck.py): the ThrowInfo behind every throw here names .?AVruntime_error@std@@; was std::logic_error. Previous lines: commit acb60c81.
    if (mine != theirs) throw std::runtime_error(*(std::string*)&DefStr("deformation and visual model batch size doesn't match"));
        if (a->count != b->count) throw std::runtime_error(*(std::string*)&DefStr("deformation model has invalid vertex count", 'B'));
#endif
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
// Restores every deformed vertex to its original (A) position and normal and clears the weights.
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

// 2026-12-15 (iteration 230): RfDir / RfPod kept. Measured: the Vec3 form (`position = posA * iw; position += posB * w; normal = nrmA * iw;
// normal += nrmB * w;`, no volatile snapshot, in-body temporaries) is 479 = 479 bytes with 8 differing: the first `+=` emits
// `fld [eax]; fadd [ecx]` (temp first) where the original has `fld [ecx]; fadd [eax]`. Tried with no change: a SceneVertex* local (477 bytes,
// 345 differing), a Vec3& position local (480), `d->dirty = 1` moved around the weight / iw lines (8 or 54), `1.0f - w` inline,
// `* d->weight` (468), `position = position + t` (534, calls 0x419f00). The normal `+=` already matches.
// 2026-12-24 (iteration 337): RfV / RfPod / RfDir retired: Refresh is written on the Vec3 members, and exact. Previous lines: commit f36ec135.
// FUNCTION: RALLYTROPHY 0x4b95b0
// original: FUN_004b95b0
// Independent deform[i] reads defer the slot LEA until after the dirty test; the n[0] snapshot restores the
// original x87 load order.
// 2026-12-24 (iteration 337): no snapshot any more: the operators of Vec3 with `normal *= inv` give that order.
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
                    // 2026-12-24 (iteration 337): whole-vector operators; the volatile snapshot (fakematch) is gone, exact together with `normal *= inv`. Previous lines: commit f36ec135.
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
// original: FUN_004b9790
float* MeshModel::Find(const float* p)
{
    float* best = 0;
    float bestD = 1e6f;
    for (unsigned i = 0; i < deform.size(); i++) {
        DeformVertex* d = deform[i]->verts;
        for (int n = deform[i]->count; n != 0; n--, d++) {
            Vec3 delta = d->position;
            delta -= *(const Vec3*)p;
            float dd = delta.SquaredLength();
            if (*(int*)&dd < *(int*)&bestD) { bestD = dd; best = &d->weight; }
        }
    }
    return best;
}

// FUNCTION: RALLYTROPHY 0x4b9830
// original: FUN_004b9830
// Pulls the deform weights of all vertices within `outer` of p towards 1: full `strength` inside `inner`, a smoothstep
// falloff in between. The comparisons are the original's (float bit patterns as ints, and one int-vs-float compare).
void MeshModel::Push(const float* p, float strength, float inner, float outer)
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
                    delta -= *(const Vec3*)p;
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
// original: FUN_004b99c0
// Copies the weight of every deform vertex into a new array (see Load).
void MeshModel::Save(float** out, int* count)
{
    int total = 0;
    for (unsigned i = 0; i < deform.size(); i++)
        total += deform[i]->count;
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
// original: FUN_004b9a60
void MeshModel::Load(const float* src, int count)
{
    int total = 0;
    for (unsigned i = 0; i < deform.size(); i++) total += deform[i]->count;
    if (total == count && count != 0) {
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

// The linker folded this copy with the identical function of another class (2026-12-24, iteration 340).
ChunkList::ChunkList() {} // 0x405580
