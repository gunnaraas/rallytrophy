/* Stage animals/props (M8, 0x416f30 group): prop array, bounds tree over triangles. */
// Formerly include/unk_416f30.h.
#ifndef ANIMAL_PATH_H
#define ANIMAL_PATH_H
#include <windows.h>
#include <vector>
#include <string>
#include "scene_object.h"

struct PropPoint : Vec3 {
    // 2026-12-15 (iteration 228): fakematch: __forceinline default ctor. With the full Stage (include/stage.h, vector<StageProp> member) in the TU, VC6 calls
    // PropPoint::PropPoint() out of line for StageProp::b in Stage::Load (1287 bytes, 674 differing); the plain `PropPoint() {}` was inlined before.
    __forceinline PropPoint() {}
    // 2026-12-25 (iteration 360): the copy constructor is the implicit one (was written out, with the same meaning). Previous lines: commit 0f928b69.
    __forceinline PropPoint& operator=(const PropPoint& o) { x = o.x; y = o.y; z = o.z; return *this; }
};
struct AnimalPath {                         // 0x24 bytes: a path segment (start, end; Load reads both), its length, nearest reset point
    PropPoint a;                           // implicit copy (std::_Construct 0x418220), operator= (0x418270), destructor
    PropPoint b;
    float length;
    int resetPoint;
    int available;                         // 0x20
};


// 2026-12-24 (iteration 339): NodeTag0, which nothing uses any more, is retired. Previous line: commit aa0cbe30.
// 2026-12-24 (iteration 339): NodeTag, which nothing uses any more, is retired. Previous line: commit aa0cbe30.
// 2026-12-24 (iteration 340): BoundsNode is in include/unk_418570.h (it was declared a second time there, as TriNode).

// 2026-12-15 (iteration 228): PropStage was a view of Stage (include/stage.h); Load / Reset / NearSphere are Stage members now (src/unk_416f30.cpp)
// and its members are Stage's (name, stageCount, list98, texCache, unk136c.., vec1378, unk139c, unk13a0, owned13a4 = the animal, recs13a8 = the props,
// ptrs13b8).
#endif
