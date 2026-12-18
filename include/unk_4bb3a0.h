// Swept-sphere trace of a scene node against its model triangles (0x4bb3a0).
#pragma once
#include <string>
#include <vector>
#include "scene_object.h"
#include "unk_4ba440.h"

struct TraceMeshPart { void* model; SceneVertex* verts; unsigned short* tris; unsigned short pad0c; unsigned short nTris; };
struct TraceMeshSet { BYTE pad[0x34]; TraceMeshPart** parts; };
class TraceMeshOwner { public: TraceMeshSet* At(int i); };   // original: FUN_004a6800
// 2026-12-18 (iteration 264): one 0x20-byte triangle record of TraceNode::triData[i] (moved from src/unk_4bb170.cpp, iteration 263):
// the plane (normal, d) and the bounding sphere (centre, radius) TraceNodeSweep 0x4bb3a0 tests.
struct TraceTri { float normal[3]; float plane; float centre[3]; float radius; };
class TraceNode : public SceneNode {
public:
    BYTE pad124[4];                    // 0x124 (mesh owner, passed as 'this' to 0x4a6800)
    // 2026-12-18 (iteration 264): the per-part triangle records are TraceTri (was std::vector<float*>*; the use cast them). Old line:
#if 0
    std::vector<float*>* triData;      // 0x128
#endif
    std::vector<TraceTri*>* triData;   // 0x128
};
float __cdecl TraceNodeSweep(TraceNode* n);   // original: FUN_004bb3a0
