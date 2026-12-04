#ifndef UNK_4B3050_H
#define UNK_4B3050_H
#include "unk_481390.h"
#include "scene_object.h"
ScenePoint operator*(float k, const ScenePoint& v); // 0x420430 (cdecl, hidden return pointer; the Vec3 overload is the same code)
unsigned int __fastcall SpecialsMask(SceneNode* node); // 0x4b3050
void __cdecl FUN_004b3470(float*, float*, float*, float*, Vec3Slot*);
void __cdecl FUN_004b3dd0(const Vec3*, const Vec3*, const Vec3*, Vec3*);
extern "C" float __cdecl fun_004b3800(float*, float*, float*, float*, float*);
extern "C" char __cdecl fun_004b3ee0(float*, float*, float*, float*, float*);
extern "C" char __cdecl fun_004b4090(float*, float*, float, float*, float*, float*, float*);
#endif
