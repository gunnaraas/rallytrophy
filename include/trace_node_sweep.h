// Swept-sphere trace of a scene node against its model triangles (0x4bb3a0).
// Formerly include/unk_4bb3a0.h.
#pragma once
#include <string>
#include <vector>
#include "scene_object.h"
#include "light.h"

// 2026-12-20 (iteration 279): the node is the ModelObject (include/model_object.h: meshes 0x124 with MeshList::At 0x4a6800, triangleCache
// 0x128 whose records vector is the triangle list), the mesh set its MeshNode (parts = chunks, std::vector<MeshChunk*> at 0x30), a part
// the MeshChunk (model = material, verts = vertices, tris = indices, nTris = triangleCount), a record the TriangleRecord (plane offset,
// circumcircle). TraceRay passes its type-1 nodes as ModelObjects.
#include "model_object.h"
#include "model_triangle_cache.h"
float __cdecl TraceNodeSweep(ModelObject* n);   // original: FUN_004bb3a0
