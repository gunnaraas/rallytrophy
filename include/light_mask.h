#ifndef LIGHT_MASK_H
#define LIGHT_MASK_H
// Formerly include/unk_4b3050.h.
#include "race.h"
#include "scene_object.h"
// 2026-12-15 (iteration 224): operator*(float, const Vec3&) 0x420430 is declared once, in include/vec3.h. Old line:
#if 0
ScenePoint operator*(float k, const ScenePoint& v); // 0x420430 (cdecl, hidden return pointer; the Vec3 overload is the same code)
#endif
unsigned int __fastcall LightMask(SceneNode* node); // 0x4b3050
// 2026-12-24 (iteration 340): the helpers of src/unk_4b3470.cpp are in include/unk_4b3470.h. Previous lines: commit a8c87605.
#endif
