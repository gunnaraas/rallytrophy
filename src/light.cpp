// Constructors of the lights, and Light::Reset.
#include <string>
#include "light.h"
#include <math.h>
#include <string.h>

// FUNCTION: RALLYTROPHY 0x4ba440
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
    color.r = 1.0f;
    color.g = 1.0f;
    color.b = 1.0f;
    color.a = 1.0f;
    specular.v[0] = 0; specular.v[1] = 0; specular.v[2] = 0; specular.v[3] = 0;
    ambient.v[0] = 0; ambient.v[1] = 0; ambient.v[2] = 0; ambient.v[3] = 0;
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

// Inline destructor. Those of DirectionalLight and SpotLight have the same bytes and are merged with it.
// FUNCTION: RALLYTROPHY 0x4ba5f0
// SYMBOL: ??1Light@@UAE@XZ

// FUNCTION: RALLYTROPHY 0x4ba600
// SYMBOL: ??_GLight@@UAEPAXI@Z
