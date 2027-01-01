// The paths of the roaming animal of a stage (Stage::animalPaths, read by Stage::LoadAnimal 0x416f30).
#ifndef ANIMAL_PATH_H
#define ANIMAL_PATH_H
#include <windows.h>
#include <vector>
#include <string>
#include "scene_object.h"

struct PathPoint : Vec3 {
    // fakematch: 2026-12-15: __forceinline constructor; as `PathPoint() {}` Stage::LoadAnimal calls it out of line
    // (1287 bytes, 674 differing).
    __forceinline PathPoint() {}
    __forceinline PathPoint& operator=(const PathPoint& o) { x = o.x; y = o.y; z = o.z; return *this; }
};
struct AnimalPath {                         // 0x24 bytes: a path segment (start, end), length, nearest reset point
    PathPoint a;                           // implicit copy (std::_Construct 0x418220), operator= (0x418270), destructor
    PathPoint b;
    float length;
    int resetPoint;
    int available;                         // 0x20
};


#endif
