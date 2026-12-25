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
// ptrs13b8). Old class:
#if 0
class PropStage {
public:
    void Load();                           // 0x416f30
    void Reset();                          // 0x417430
    int NearSphere(const float* p, float r); // 0x417e60
    int unk0;                              // 0x00
    int stageCount;                        // 0x04: stage number
    std::string name;                      // 0x08: track directory
    BYTE pad00[0x98 - 0x18];
    BYTE list98[0x14];                     // 0x98: StList (Stage::list98), passed on to ModelBlob
    BYTE pad01[0xd4 - 0xac];
    BYTE texCache[0x20];                   // 0xd4: StTexCache (Stage::texCache), passed on to ModelBlob
    BYTE pad0[0x136c - 0xf4];
    int f136c, f1370, f1374;
    float cx, cy, cz;                      // 0x1378
    BYTE pad1[0x139c - 0x1384];
    int f139c;
    int f13a0;                             // 0x13a0
    struct AnimalObj* animal;              // 0x13a4: the roaming animal (Load)
    std::vector<StageProp> props;          // 0x13a8
    std::vector<void*> ptrs;               // 0x13b8
    BYTE pad3[0x13f4 - 0x13c8];
    int f13f4;
};
#endif
#endif
