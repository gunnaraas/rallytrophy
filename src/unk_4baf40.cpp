// 2026-12-14 (TU split, iteration 172): the merged unk_4ba440.cpp held five original TUs, cut at the ctype<wchar_t>::id pairs 0x4ba5c0, 0x4baf10,
// 0x4bb100, 0x4bb140 (tools/tu/boundary_map.py). This file: 0x4baf40..0x4baf90 (pair 0x4bb100): DynamicMesh.
#include <string>
#include "unk_4ba440.h"
#include <math.h>
#include <string.h>

// FUNCTION: RALLYTROPHY 0x4baf40
// SYMBOL: ??0DynamicMesh@@QAE@XZ
DynamicMesh::DynamicMesh()
{
    material = 0;
    vertices = 0;
    indices = 0;
    vertexCount = 0;
    triangleCount = 0;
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
    vertexCount = o->vertexCount;
    material = o->material;
    f18 = o->f18;
    f24 = o->f24;
    f1c = o->f1c;
    triangleCount = o->triangleCount;
    vertices = (EffectVertex*)new SceneVertex[vertexCount];
    indices = new unsigned short[triangleCount * 3];
    memcpy(vertices, o->vertices, vertexCount * sizeof(SceneVertex));
    memcpy(indices, o->indices, triangleCount * 3 * 2);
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
    if (vertices)
        delete[] (SceneVertex*)vertices;
    delete[] indices;
    if (obj)
        delete obj;
}

