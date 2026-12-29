// Translation unit 0x4baf40..0x4baf90 (ctype pair 0x4bb100).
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

// Copies material, vertices and indices into new arrays. The buffers and the animator are not shared: the copy has none. The old
// arrays are not freed (only the copy constructor calls it).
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
