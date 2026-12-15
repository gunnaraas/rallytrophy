// 2026-12-14 (iteration 173): IntVec::Resize 0x4b83a0 is a vector<int>::resize instance (COMDAT) sitting in the previous TU's segment 0x4b79f1..0x4b85b0 (pair 0x4b8590); the SceneEntry code 0x4b8640.. is the TU of unk_4b8b10.cpp (pair 0x4b9af0); not split.
// Scene entry (0x4b83a0-0x4b8b10).
#include "unk_4b83a0.h"
#include <string.h>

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
SceneEntry::SceneEntry(): flag2c(0), meshes(), sets()
{
    count44 = 0;
    count40 = 0;
    pad50 = 0;
    verts = 0;
    polys = 0;
}

// The two clears are inlined vector::resize(0) (T x = T() by value is the dead zero store at esp+0x14);
// meshes goes through the out-of-line Size() 0x414460.
static inline void Resize0M(MeshVec* v, unsigned n, EntryMesh* x)
{
    unsigned s = v->Size();
    if (s < n)
        v->Ins(v->end(), n - s, x);
    else if (n < s)
        v->Erase(v->begin() + n, v->end());
}
template <class V, class T> static inline void Resize0(V* v, unsigned n, T x)
{
    if (v->size() < n)
        v->insert(v->end(), n - v->size(), x);
    else if (n < v->size())
        v->Erase(v->begin() + n, v->end());
}
// FUNCTION: RALLYTROPHY 0x4b8680
// SYMBOL: ??4SceneEntry@@QAEAAV0@ABV0@@Z
// Deep-copy assignment; the original leaks the copied sets, then calls LinkDeformVertices 0x4b9170 and returns its
// eax.
// History: analysis/history/unk_4b83a0.md
SceneEntry& SceneEntry::operator=(const SceneEntry& o)
{
    int i;
    delete[] verts;
    delete polys;
    for (i = 0; (unsigned)i < meshes.size(); i++)
        delete meshes[i];
    for (i = 0; (unsigned)i < sets.size(); i++) {
        delete[] sets[i]->mats;
        delete sets[i];
    }
    Resize0(&sets, 0, (EntryMatSet*)0);
    Resize0M(&meshes, 0, (EntryMesh*)0);
    for (i = 0; (unsigned)i < o.meshes.size(); i++)
        {
        EntryMesh* m = new EntryMesh(*o.meshes[i]);
        MeshVec* r = &meshes;
        r->Ins(r->end(), 1, m);
    }
    head[0] = o.head[0]; head[1] = o.head[1]; head[2] = o.head[2]; head[3] = o.head[3];
    head[4] = o.head[4]; head[5] = o.head[5]; head[6] = o.head[6]; head[7] = o.head[7];
    head[8] = o.head[8]; head[9] = o.head[9]; head[10] = o.head[10];
    flag2c = o.flag2c;
    count40 = o.count40;
    count44 = o.count44;
    if (count40 || count44) {
        verts = new EntryVec3[count40];
        polys = new unsigned int[count44 * 4];
        memcpy(verts, o.verts, count40 * sizeof(EntryVec3));
        memcpy(polys, o.polys, count44 * 16);
    }
    for (i = 0; (unsigned)i < o.sets.size(); i++) {
        EntryMatSet* os = o.sets[i];
        EntryMatSet* s = new EntryMatSet;
        s->count = os->count;
        s->extra = os->extra;
        s->mats = new EntryMat[s->count];
        memcpy(s->mats, os->mats, s->count * sizeof(EntryMat));
    }
    return LinkDeformVertices();
}

// FUNCTION: RALLYTROPHY 0x4b89f0
SceneEntry::~SceneEntry()
{
    unsigned i;
    for (i = 0; (unsigned)i < meshes.size(); i++)
        delete meshes[i];
    for (i = 0; (unsigned)i < sets.size(); i++) {
        delete[] sets[i]->mats;
        delete sets[i];
    }
    delete[] verts;
    delete polys;
}
