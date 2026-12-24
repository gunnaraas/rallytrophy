#ifndef UNK_4B3050_H
#define UNK_4B3050_H
#include "unk_481390.h"
#include "scene_object.h"
// 2026-12-15 (iteration 224): operator*(float, const Vec3&) 0x420430 is declared once, in include/vec3.h. Old line:
#if 0
ScenePoint operator*(float k, const ScenePoint& v); // 0x420430 (cdecl, hidden return pointer; the Vec3 overload is the same code)
#endif
unsigned int __fastcall SpecialsMask(SceneNode* node); // 0x4b3050
#if 0 // 2026-12-18 (iteration 267): named BarycentricWeights. Old line:
void __cdecl FUN_004b3470(float*, float*, float*, float*, Vec3Slot*);
#endif
// 2026-12-22 (iteration 288): the weights are a Vec3 (Car::SunFactor's declaration already writes them into a Vec3). Previous line
// (commit 616d4ef): `void __cdecl BarycentricWeights(float*, float*, float*, float*, Vec3Slot*); // 0x4b3470`.
void __cdecl BarycentricWeights(float*, float*, float*, float*, Vec3*); // 0x4b3470
void __cdecl ClosestPointOnSegment(const Vec3*, const Vec3*, const Vec3*, Vec3*);
extern "C" float __cdecl fun_004b3800(float*, float*, float*, float*, float*);
extern "C" char __cdecl fun_004b3ee0(float*, float*, float*, float*, float*);
extern "C" char __cdecl fun_004b4090(float*, float*, float, float*, float*, float*, float*);
#endif
