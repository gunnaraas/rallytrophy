// ChunkList (0x4b9b20/0x4b9b50). 2026-12-14 (iteration 173): split from unk_4b8b10.cpp: after pair 0x4b9af0, same segment 0x4b9b11..0x4ba430 (pair 0x4ba410) as unk_4b9d30.cpp (not merged: no shared state shown).
#include <string>
#include <string.h>
#include <math.h>
#include <stdexcept>
#include "unk_4b8b10.h"

// 2026-12-24 (iteration 336): ChunkVec / ChunkInsert were the std::vector::push_back. Previous lines: commit f36ec135.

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
        if (c->material->flags & 0x100) items.push_back(model->chunks[i]);
    }
}

