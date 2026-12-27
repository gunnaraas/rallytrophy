// Replay/ghost record list and mesh-set helpers (0x4018f0-0x4021b0).
// Formerly include/unk_4018f0.h.
#ifndef RECORDER_INCLUDES_H
#define RECORDER_INCLUDES_H
#include <windows.h>

// 2026-12-15 (iteration 227): RecFile is File (rallytrophy.h; ctor 0x4a4d40, dtor 0x4a4d90, Open 0x4a4f50, Close 0x4a5d00, Write 0x4a5e90,
// Read 0x4a5e00).
#include "rallytrophy.h"
#include "model_object.h"

// 2026-12-16 (iteration 247): RecList was a view of RecPool (include/unk_401000.h: Stop 0x4013b0, Reset 0x401880, Alloc 0x4018d0 are RecPool's;
// Append 0x4018f0 is RecPool::Insert; Save / WriteTo / Load / ReadFrom moved there; RecNode is RecSlot, extra is lastTime).
#include "rec_pool.h"

// 2026-12-15 (iteration 239): MeshPoint / MeshElem / MeshSet moved to include/mesh_set.h (the comment lines with them).
#include "mesh_set.h"
#endif
