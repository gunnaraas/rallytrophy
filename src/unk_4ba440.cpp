// 2026-12-14 (TU split, iteration 172): the merged unk_4ba440.cpp held five original TUs, cut at the ctype<wchar_t>::id pairs 0x4ba5c0, 0x4baf10,
// 0x4bb100, 0x4bb140 (tools/tu/boundary_map.py). This file: 0x4ba440..0x4ba5a0 (pair 0x4ba5c0): the ShadowObject constructors.
// Shadow caster hierarchy, view frustum, dynamic mesh (0x4ba440-0x4bb240).
#include <string>
#include "unk_4ba440.h"
#include <math.h>
#include <string.h>

extern float DAT_004e134c;
extern float DAT_004e1348;

// FUNCTION: RALLYTROPHY 0x4ba440
// Three empty-destructor members (header) reproduce the original EH state 3 after the base constructor.
ShadowObject::ShadowObject()
{
    type = 2;
    kind = 0;
    Reset();
}

// FUNCTION: RALLYTROPHY 0x4ba4a0
void ShadowObject::Reset()
{
    id = 1;
    color.x = 1.0f;
    color.y = 1.0f;
    color.z = 1.0f;
    color134 = 1.0f;
    f138[0] = 0; f138[1] = 0; f138[2] = 0; f138[3] = 0;
    f148[0] = 0; f148[1] = 0; f148[2] = 0; f148[3] = 0;
    f158 = 1000.0f;
    f15c = 1.0f;
    f160 = 0;
    f164 = 1.0f;
    f168 = 0;
    f16c = 3.1415927f;
    f170 = 3.1415927f;
    f174 = 1.0f;
    float* w = world.m;
    w[3] = 0; w[2] = 0; w[1] = 0;
    w[7] = 0; w[6] = 0; w[4] = 0;
    w[11] = 0; w[9] = 0; w[8] = 0;
    w[14] = 0; w[13] = 0; w[12] = 0;
    w[15] = 1.0f; w[10] = 1.0f; w[5] = 1.0f; w[0] = 1.0f;
}

// FUNCTION: RALLYTROPHY 0x4ba580
ShadowObjectB::ShadowObjectB()
{
    kind = 1;
}

// FUNCTION: RALLYTROPHY 0x4ba5a0
ShadowCaster::ShadowCaster()
{
    kind = 2;
}

