// 2026-12-14 (TU split, iteration 172): the merged unk_4ba440.cpp held five original TUs, cut at the ctype<wchar_t>::id pairs 0x4ba5c0, 0x4baf10,
// 0x4bb100, 0x4bb140 (tools/tu/boundary_map.py). This file: 0x4baf40..0x4baf90 (pair 0x4bb100): DynamicMesh.
// Formerly src/unk_4baf40.cpp.
#include <string>
#include "light.h"
#include <math.h>
#include <string.h>

// FUNCTION: RALLYTROPHY 0x4baf40
// SYMBOL: ??0MeshChunk@@QAE@XZ
MeshChunk::MeshChunk()
{
    material = 0;
    vertices = 0;
    indices = 0;
    vertexCount = 0;
    triangleCount = 0;
    animator = 0;
    transformOwner = 0;
    bufferGroup = 0;
    lightState = 0;
    vertexStart = 0;
    indexStart = 0;
    vertexBuffer = 0;
    indexBuffer = 0;
    depth = 0;
}

// FUNCTION: RALLYTROPHY 0x4baf70
// SYMBOL: ??0MeshChunk@@QAE@ABU0@@Z
MeshChunk::MeshChunk(const MeshChunk& o)
{
    Copy(&o);
    depth = 0;
}

// FUNCTION: RALLYTROPHY 0x4baf90
MeshChunk::~MeshChunk()
{
    if (vertices)
        delete[] vertices;
    delete[] indices;
    if (animator)
        delete animator;
}

// FUNCTION: RALLYTROPHY 0x4bafe0
MeshChunk* MeshChunk::Copy(const MeshChunk* o)
{
    vertexCount = o->vertexCount;
    material = o->material;
    transformOwner = o->transformOwner;
    lightState = o->lightState;
    bufferGroup = o->bufferGroup;
    triangleCount = o->triangleCount;
    vertices = new SceneVertex[vertexCount];
    indices = new unsigned short[triangleCount * 3];
    memcpy(vertices, o->vertices, vertexCount * sizeof(SceneVertex));
    memcpy(indices, o->indices, triangleCount * 3 * 2);
    vertexStart = 0;
    indexStart = 0;
    vertexBuffer = 0;
    indexBuffer = 0;
    animator = 0;
    return this;
}
