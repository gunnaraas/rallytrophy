#ifndef ANIMAL_TRACE_H
#define ANIMAL_TRACE_H
// Formerly include/unk_417540.h.
// Types for Stage::FUN_00417540 (per-player animal/prop update). Offsets are Stage-relative (see src/unk_417540.cpp).
#include "race.h"
#include "race_scene.h"
// 2026-12-15 (iteration 228): AnimalPart::SetColour was MeshSet::Interp 0x4021b0 (include/unk_4018f0.h); old text:
#if 0
struct AnimalPart { void SetColour(float k); };   // 0x4021b0
#endif

// 2026-12-19 (iteration 277): AnimalTrace was a view of the TriCollector (Erase 0x484380 = TriVector::Erase, Cast 0x418b90 =
// TriCollector::Cast): Stage::UpdateAnimal calls them on its trace (src/unk_416f30.cpp). Old text:
#if 0
struct AnimalTrace {                   // the query object at Stage+0x13b8 (G2_Trace-like)
    void Erase(void* first, void* last);                                   // 0x484380
    float Cast(float radius, float* from, float* dir, float* hitNormal, void* unused); // 0x418b90
};
#endif
#endif
