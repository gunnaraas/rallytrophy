// Scene entry (0x70 bytes; ctor 0x4b8640, operator= 0x4b8680, dtor 0x4b89f0) and an out-of-line vector<int>
// resize (0x4b83a0). Layout from the pseudocode of those functions.
// Formerly include/unk_4b83a0.h.
#ifndef INT_VEC_H
#define INT_VEC_H
#include <vector>
#include "mesh_chunk.h"

class IntVec : public std::vector<int> {
public:
    void Resize(unsigned int n, const int& x);       // 0x4b83a0
};

// 2026-12-24 (iteration 336): SceneEntry / EntryBase were the MeshModel (include/unk_4b8b10.h), EntryMatSet the DeformList, MeshVec / SetVec its std::vectors. Previous lines: commit f36ec135.
#include "mesh_model.h"
#endif
