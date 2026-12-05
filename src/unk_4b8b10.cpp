// Mesh container / deformation model (0x4b8b10-0x4b9b50). Map: analysis/range-4b7a40.md
#include <string>
#include <string.h>
#include <math.h>
#include <stdexcept>
#include "unk_4b8b10.h"

extern int DAT_00573bc0[];
extern unsigned short __cdecl SaveSceneControlWord();          // original: FUN_004a7da0 (GetFpuControlWord)
extern void __cdecl RestoreSceneControlWord(unsigned short word); // original: FUN_004a7d90 (SetFpuControlWord)

struct PointCopy {
    float x, y, z;
    __forceinline PointCopy(const float* p) { x=p[0]; y=p[1]; z=p[2]; }
};

// FUNCTION: RALLYTROPHY 0x4b8b10
// ScenePoint min/max locals with whole-point stores (a = minP, b = maxP) reproduce the extra frame slot and the fstp order.
// Axis-aligned bounds (bounds.a = min, bounds.b = max) of all chunk vertices.
void MeshModel::ComputeBounds()
{
    ScenePoint minP(1000000.0f,1000000.0f,1000000.0f);
    ScenePoint maxP(-1000000.0f,-1000000.0f,-1000000.0f);
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* c = chunks[i];
        SceneVertex* v = c->vertices;
        for (int n = c->count; n > 0; n--, v++) {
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
    bounds.a = minP;
    bounds.b = maxP;
}

// FUNCTION: RALLYTROPHY 0x4b8c30
// Was: 529/529 bytes, one instruction displaced: the original moves the saved control word into ebp after the three min
// stores, VC6 does it right after the call. Tried 2026-12-03: decl orders of cw/min/max/dist, int vs unsigned, split
// declare/assign, copy local: no change (only worse).
// 2026-12-04 (rung 7): ~35 more variants, no gain (26 bytes): cw declared after min/max/maxDistSq (call moves after stores, 37-448 bytes), const/int/register/short cw, comma-style, sphere hoisted, per-member min/max inits, left-counter loop.
// 2026-12-04 (rung 10): exact. The control word is an unsigned short, as model_triangle_cache.cpp defines the pair (fstcw/fldcw on a 16-bit local); with the 16-bit return, local and parameter VC6 copies ax to ebp after the min stores. Swept return x local x parameter types (48 builds): every all-16-bit combination is exact, any int in the chain is not.
// Axis-aligned bounds, radius around the origin and the bounding sphere of all chunk vertices.
void MeshModel::ComputeBoundsAndSphere()
{
    unsigned short controlWord = SaveSceneControlWord();
    ScenePoint minP(1000000000000.0f, 1000000000000.0f, 1000000000000.0f);
    ScenePoint maxP(-1000000000000.0f, -1000000000000.0f, -1000000000000.0f);
    float maxDistSq = 0;
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* c = chunks[i];
        SceneVertex* v = c->vertices;
        for (int n = c->count; n > 0; n--, v++) {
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
    bounds.a = minP;
    bounds.b.x = maxP.x;
    bounds.b.y = maxP.y;
    bounds.e = (float)sqrt(maxDistSq);
    bounds.b.z = maxP.z;
    SceneSphere sphere;
    sphere.ResetPoints();
    for (unsigned j = 0; j < chunks.size(); j++) {
        MeshChunk* c = chunks[j];
        sphere.AppendVertices(c->vertices, c->count, 0);
    }
    sphere.Build();
    bounds.SetSphere(sphere.center, sphere.radius);
    RestoreSceneControlWord(controlWord);
}

// FUNCTION: RALLYTROPHY 0x4b8e50
// original: FUN_004b8e50
void MeshModel::Translate(const float* d)
{
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* c = chunks[i];
        SceneVertex* v = c->vertices;
        for (int n = c->count; n > 0; n--, v++) {
            v->position.x = v->position.x + d[0];
            v->position.y = v->position.y + d[1];
            v->position.z = d[2] + v->position.z;
        }
    }
    float* p = extra;
    for (int n = extraCount; n > 0; n--, p += 3) {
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
        for (int n = c->count; n > 0; n--, v++) {
            v->position.x = v->position.x * s[0];
            v->position.y = v->position.y * s[1];
            v->position.z = s[2] * v->position.z;
        }
    }
    float* p = extra;
    for (int n = extraCount; n > 0; n--, p += 3) {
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
        if (c->count > 0) {
            do {
                Xform((float*)p, m);
                n++;
                p++;
            } while (n < (int)c->count);
        }
    }
    float* p = extra;
    for (int k = 0; k < extraCount; k++, p += 3) Xform(p, m);
}

// FUNCTION: RALLYTROPHY 0x4b90b0
// original: FUN_004b90b0 (the vector at vertex +0xc, same matrix math)
void MeshModel::TransformNormals(const float* m)
{
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* c = chunks[i];
        SceneVertex* v = c->vertices;
        int n = 0;
        if (c->count > 0) {
            do {
                Xform(&v->position.x + 3, m);
                n++;
                v++;
            } while (n < (int)c->count);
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

#include <memory>
void __cdecl StageFree(void* p);           // 0x4bd000
struct ChunkVec {                          // std::vector<MeshChunk**> layout
    std::allocator<int> allocator;
    int* first;
    int* last;
    int* end;
    void Insert(int* P, unsigned int M, const int& X);   // 0x4bc680 out of line
    int* Ucopy(int* f, int* l, int* d);    // 0x424320
    void Ufill(int* d, unsigned int n, const int* x); // 0x424350
    void Destroy(int* f, int* l);          // 0x403130
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
    unsigned int SizeCall();               // 0x414460 out of line
};
void __cdecl StageConstruct(int* p, const int& v); // 0x403140
static __forceinline void ChunkInsert(ChunkVec* v, int* P, unsigned int M, const int& X)
{
    if ((unsigned int)(v->end - v->last) < M) {
        unsigned int n = v->Size() + (M < v->Size() ? v->Size() : M);
        int* s = v->allocator.allocate(n, (void*)0);
        int* q = s;
        for (int* f = v->first; f != P; ++q, ++f)
            StageConstruct(q, *f);
        v->Ufill(q, M, &X);
        v->Ucopy(P, v->last, q + M);
        v->Destroy(v->first, v->last);
        StageFree(v->first);
        v->end = s + n;
        v->last = s + v->SizeCall() + M;
        v->first = s;
    } else if ((unsigned int)(v->last - P) < M) {
        v->Ucopy(P, v->last, P + M);
        v->Ufill(v->last, M - (v->last - P), &X);
        for (int* p = P; p != v->last; ++p)
            *p = X;
        v->last += M;
    } else {
        v->Ucopy(v->last - M, v->last, v->last);
        int* d = v->last;
        for (int* f = v->last - M; P != f; )
            *--d = *--f;
        for (int* p = P; p != P + M; ++p)
            *p = X;
        v->last += M;
    }
}

static inline int BudgetId(int x) { return x; }   // discarded call: burns one inline expansion (see SetDeformSource)

struct DefStr {                            // std::string(const char*) as the original expands it: Tidy(false); assign(s, strlen(s))
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
    void Tidy(bool built);                              // 0x402700
    void AssignCall(const char* s, unsigned int n);     // 0x404ba0
    bool Grow(unsigned int n, bool trim);               // 0x402980
    void Eos(unsigned int n);                           // 0x402960
    DefStr(const char* s, char, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
    DefStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); AssignCall(s, strlen(s)); }
    ~DefStr() { std::string* p = (std::string*)this; p->~basic_string(); }
};

// FUNCTION: RALLYTROPHY 0x4b91c0
// MATCH 2026-11-13 (was 124 insns differ): the first throw's string copy stays out of line and the second expands only
// because one discarded inline call (BudgetId) ends the function (inline budget is spent from the last statement back);
// ScenePoint operator= copies for posA/posB/nrmA/nrmB give the original's d / d+0x14 induction pair and store order;
// d read before sa/sb; loop counter incremented last in the for-increment list.
// original: FUN_004b91c0
void MeshModel::SetDeformSource(MeshModel* other)
{
    if (!other) return;
    unsigned mine = chunks.size();
    unsigned theirs = other->chunks.size();
    if (mine != theirs) throw std::logic_error(*(std::string*)&DefStr("deformation and visual model batch size doesn't match"));
    for (unsigned i = 0; i < chunks.size(); i++) {
        MeshChunk* a = chunks[i];
        MeshChunk* b = other->chunks[i];
        if (a->count != b->count) throw std::logic_error(*(std::string*)&DefStr("deformation model has invalid vertex count", 'B'));
        DeformList* l = new DeformList;
        l->count = a->count;
        l->dirty = 1;
        l->verts = new DeformVertex[l->count];
        DeformVertex* d = l->verts;
        SceneVertex* sa = a->vertices;
        SceneVertex* sb = b->vertices;
        { ChunkVec* v = (ChunkVec*)&deform; v->Insert(v->last, 1, *(int*)&l); }
        for (int n = 0; n < l->count; d++, sa++, sb++, n++) {
            d->dirty = 1;
            d->weight = 0;
            d->vertex = (SceneVertex*)sa;
            d->posA = sa->position;
            d->posB = sb->position;
            d->nrmA = *(ScenePoint*)((float*)sa + 3);
            d->nrmB = *(ScenePoint*)((float*)sb + 3);
        }
    }
    BudgetId(1);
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
            d->vertex->position = d->posA;
            d->vertex->normal = d->nrmA;
        }
    }
    dirtyCount = 0;
}

struct RfV { float p[3]; float n[3]; };
#define RV ((RfV*)d->vertex)
struct RfPod { float x, y, z; };
struct RfDir { RfPod* Scale(RfPod* out, float k) const; };           // 0x40b0c0 (Vec3::operator*(float)), hidden POD result
// FUNCTION: RALLYTROPHY 0x4b95b0
// logic complete; float/int fast-rsqrt and Vec scale temporaries differ in codegen
// original: FUN_004b95b0
// Tried 2026-10-31: scale temps as a POD hidden-result call (no EH frame, matches stack size 0x48 and call shapes) + per-use d->vertex reloads; 106->~40 insns differ. Left: deform[i] pointer reuse at loop top (orig esi/ebx split), fadd operand order of the nrmB add, fst vs fstp+fld of z and x*x+y*y+z*z load order.
// Tried 2026-10-31 night (re-pass): slot pointer `pl=&deform[i]` with count via (*pl)->count and temp-ordered nrmB x add 23->19 insns; left: orig loads l before lea of slot (esi/ebx pair), fstp+fld reload of n[2] and x*x+y*y+z*z load order; ~25 more variants (volatile slot/l reads, count-first, temp orders, volatile n[2], q chains) were no better.
// Pass 2026-11-15 (r17): n[] normal read via `nn = &d->vertex->position.x + 3` (not CSE'd with the RV store) + one-expression x*x+y*y+z*z + `RV->n[0] += pt4->x`: 21 -> 12 insns, 473 -> 476 bytes. Left: l loaded before lea of slot (esi/ebx), count before dirty store; ~20 pl/l/count orderings (double deform[i], int dt, n first) all worse.
// Match 2026-11-25 (from PR #88, ODanielCosta): independent deform[i] reads defer the slot LEA until after the dirty test; the n[0] snapshot restores the original x87 load order.
// 2026-11-18: real-vector double deform[i] / begin()[i] / *(begin()+i) / int dd=l->dirty / int c=count forms (~20) all worse (37-41 insdiff vs 11): any separate l=deform[i] flips edi/ebx (begin/i/dirty regs) globally.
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
                    RfPod t; RfPod* pt = ((RfDir*)&d->posA)->Scale(&t, iw);
                    d->vertex->position.x = pt->x; d->vertex->position.y = pt->y; d->vertex->position.z = pt->z;
                    RfPod t2; RfPod* pt2 = ((RfDir*)&d->posB)->Scale(&t2, w);
                    d->vertex->position.x += pt2->x;
                    d->vertex->position.y += pt2->y;
                    d->vertex->position.z += pt2->z;
                    RfPod t3; RfPod* pt3 = ((RfDir*)&d->nrmA)->Scale(&t3, iw);
                    float* nv = &d->vertex->position.x + 3;
                    nv[0] = pt3->x; nv[1] = pt3->y; nv[2] = pt3->z;
                    RfPod t4; RfPod* pt4 = ((RfDir*)&d->nrmB)->Scale(&t4, w);
                    float oldN = *(volatile float*)&RV->n[0]; // fakematch: forces n[0] to load before pt4->x, as in the original
                    RV->n[0] = oldN + pt4->x;
                    RV->n[1] += pt4->y; RV->n[2] += pt4->z;
                    float* nn = &d->vertex->position.x + 3; float q = nn[0] * nn[0] + nn[1] * nn[1] + nn[2] * nn[2];
                    int bits = *(int*)&q;
                    int r = DAT_00573bc0[(bits >> 12) & 0xfff] + 0x3f800000 + (-(int)((bits * 2 + 0x81000001U) & 0xfe000000) >> 2);
                    r &= 0x7fffffff;
                    float inv = *(float*)&r;
                    RV->n[0] = inv * RV->n[0];
                    RV->n[1] = inv * RV->n[1];
                    RV->n[2] = inv * RV->n[2];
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
            PointCopy delta(&d->posA.x);
            delta.x -= p[0]; delta.y -= p[1]; delta.z -= p[2];
            float dd = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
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
                    PointCopy delta(&d->posA.x);
                    delta.x -= p[0];
                    delta.y -= p[1];
                    delta.z -= p[2];
                    float dist2 = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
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

// FUNCTION: RALLYTROPHY 0x4b9b20
// original: FUN_004b9b20
ChunkList::~ChunkList() {}

// FUNCTION: RALLYTROPHY 0x4b9b50
// push_back is really an inlined vector::insert(end(), 1, x) with x a reference to the chunk element (see StageInsert in unk_40c280.cpp)
// original: FUN_004b9b50
void ChunkList::AddFlagged(MeshModel* model)
{
    for (unsigned i = 0; i < model->chunks.size(); i++) {
        MeshChunk* c = model->chunks[i];
        MeshChunk** e = &model->chunks[i];
        if (c->material->flags & 0x100) { ChunkVec* v = (ChunkVec*)&items; ChunkInsert(v, v->last, 1, *(int*)e); }
    }
}
