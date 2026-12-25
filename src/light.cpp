// 2026-12-14 (TU split, iteration 172): the merged unk_4ba440.cpp held five original TUs, cut at the ctype<wchar_t>::id pairs 0x4ba5c0, 0x4baf10,
// 0x4bb100, 0x4bb140 (tools/tu/boundary_map.py). This file: 0x4ba440..0x4ba5a0 (pair 0x4ba5c0): the ShadowObject constructors.
// Formerly src/unk_4ba440.cpp.
// Shadow caster hierarchy, view frustum, dynamic mesh (0x4ba440-0x4bb240).
#include <string>
#include "light.h"
#include <math.h>
#include <string.h>


// FUNCTION: RALLYTROPHY 0x4ba440
// Three empty-destructor members (header) reproduce the original EH state 3 after the base constructor.
Light::Light()
{
    type = 2;
    kind = 0;
    Reset();
}

// FUNCTION: RALLYTROPHY 0x4ba4a0
void Light::Reset()
{
    lightMask = 1;
    color.x = 1.0f;
    color.y = 1.0f;
    color.z = 1.0f;
    colorAlpha = 1.0f;
    specular[0] = 0; specular[1] = 0; specular[2] = 0; specular[3] = 0;
    ambient[0] = 0; ambient[1] = 0; ambient[2] = 0; ambient[3] = 0;
    range = 1000.0f;
    falloff = 1.0f;
    attenuation0 = 0;
    attenuation1 = 1.0f;
    attenuation2 = 0;
    theta = 3.1415927f;
    phi = 3.1415927f;
    intensity = 1.0f;
    float* w = world.m;
    w[3] = 0; w[2] = 0; w[1] = 0;
    w[7] = 0; w[6] = 0; w[4] = 0;
    w[11] = 0; w[9] = 0; w[8] = 0;
    w[14] = 0; w[13] = 0; w[12] = 0;
    w[15] = 1.0f; w[10] = 1.0f; w[5] = 1.0f; w[0] = 1.0f;
}

// FUNCTION: RALLYTROPHY 0x4ba580
DirectionalLight::DirectionalLight()
{
    kind = 1;
}

// FUNCTION: RALLYTROPHY 0x4ba5a0
SpotLight::SpotLight()
{
    kind = 2;
}

// FUNCTION: RALLYTROPHY 0x4ba5f0
// SYMBOL: ??1Light@@UAE@XZ
// The inline destructor, behind the guard pair; those of DirectionalLight and SpotLight are the same bytes and merged with it (2026-12-24, iteration 348).

// FUNCTION: RALLYTROPHY 0x4ba600
// SYMBOL: ??_GLight@@UAEPAXI@Z
