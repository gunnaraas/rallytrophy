/* The paths of the roaming animal of a stage (Stage::animalPaths, read by Stage::Load 0x416f30). */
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
    __forceinline PropPoint& operator=(const PropPoint& o) { x = o.x; y = o.y; z = o.z; return *this; }
};
struct AnimalPath {                         // 0x24 bytes: a path segment (start, end; Load reads both), its length, nearest reset point
    PropPoint a;                           // implicit copy (std::_Construct 0x418220), operator= (0x418270), destructor
    PropPoint b;
    float length;
    int resetPoint;
    int available;                         // 0x20
};


#endif
