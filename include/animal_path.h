// The paths of the roaming animal of a stage (Stage::animalPaths, read by Stage::LoadAnimal 0x416f30).
#ifndef ANIMAL_PATH_H
#define ANIMAL_PATH_H
#include <windows.h>
#include <vector>
#include <string>
#include "scene_object.h"

struct AnimalPath {                         // 0x24 bytes: a path segment (start, end), length, nearest reset point
    Point3 a;                           // implicit copy (std::_Construct 0x418220), operator= (0x418270), destructor
    Point3 b;
    float length;
    int resetPoint;
    int available;                         // 0x20
};


#endif
