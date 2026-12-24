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
MeshModel::MeshModel()
{
    polyCount = 0;
    extraCount = 0;
    dirtyCount = 0;
    extra = 0;
    polys = 0;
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
    if (extra) {
        delete[] extra;
    }
    delete polys;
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
    extraCount = o.extraCount;
    polyCount = o.polyCount;
    if (extraCount != 0 || polyCount != 0) {
        extra = new ScenePoint[extraCount];
        polys = new unsigned int[polyCount * 4];
        memcpy(extra, o.extra, extraCount * sizeof(ScenePoint));
        memcpy(polys, o.polys, polyCount * 16);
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
    delete[] extra;
    delete polys;
}
