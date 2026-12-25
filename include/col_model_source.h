// Raw source-mesh layout read by the ColModel constructor 0x419f30 (inferred from pseudocode).
// Formerly include/unk_419f30.h.
#ifndef COL_MODEL_SOURCE_H
#define COL_MODEL_SOURCE_H
class Vec3;
struct ColSrcObj { char pad[0xb8]; int surfaceId; };
struct ColSrcTri { ColSrcObj* obj; int a, b, c; };   // 0x10
struct ColSrcMesh {
    char pad[0x40];
    int nVerts;                  // 0x40
    int nTris;                   // 0x44
#if 0 // 2026-12-18 (iteration 265): the vertices are Vec3 (0xc each; ColModel 0x419f30 reads them as Vec3 copies / -=). Old line:
    float* verts;                // 0x48 (3 floats each)
#endif
    Vec3* verts;                 // 0x48
    ColSrcTri* tris;             // 0x4c
};
#endif
