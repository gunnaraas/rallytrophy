// The glow and lens flare sprites of the street lamps on city stages (CityLight).
#include "race.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "snow_fall.h"
#include "city_light.h"
#include "scene_object.h"
#include <math.h>
#include "view_depth.h"

#include "float_to_int.h"
#include "texture_cache.h"

// Makes a lamp at the place of the node `source` and loads the flare textures into the sprites that have none.
// fakematch: 2027-01-02: `above` is declared inside the `if`, a place found by search; in front of it the operand
// order of one sum differs.
// FUNCTION: RALLYTROPHY 0x46eec0
// History: analysis/history/city_light.md
CityLight::CityLight(SceneNode* source, TextureCacheState* loader, Sprite* glowSprite, Sprite* flareSprite)
{
    lightMask = 0;
    name = source->name;
    glow = glowSprite;
    flare = flareSprite;
    local = source->local;
    type = 5;
    local.position = source->position;
    if (source->parent) {
        SceneNode* above = source->parent;
        SceneTransform tmp(above->local);
        tmp.position = above->position;
        local.Multiply(&tmp);
    }
    position = local.translation();
    local.position.Clear();
    ownBounds.SetOriginSphere(3.0f);
    ownBounds.Enable(1);
    if (loader) {
        if (glow && glow->texture == 0) {
            glow->texture = loader->Load("data/global/flares/cityglow.tga", 0x40);
        }
        if (flare && flare->texture == 0) {
            flare->texture = loader->Load("data/global/flares/cityflare.tga", 0x40);
        }
    }
    exponent = 1.0f;
    scale = 1.0f;
    size = 1.5f;
    bias = 0;
    Vec3 up = *(Vec3*)&local.m[4];
    Vec3 right = *(Vec3*)&local.m[0];
    corner[0] = up * -0.75f;
    corner[3] = up * -0.75f;
    corner[1] = up * 0.75f;
    corner[2] = up * 0.75f;
    corner[0] += right * 1.5f;
    corner[1] += right * 1.5f;
    corner[2] -= right * 1.5f;
    corner[3] -= right * 1.5f;
}


// FUNCTION: RALLYTROPHY 0x46f2e0
// SYMBOL: ??_GCityLight@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x46f300
CityLight::~CityLight()
{
}

// Sets the texture coordinates of the flare quad: the unit square turned by (c, s) about its center; ms is -s.
// Both calls must pass `ms` as one variable by reference, for the match.
inline void FlareUV(SceneVertex* v, float c, const float& s, const float& ms)
{
    v[0].u = 0.5f - c - s;
    v[0].v = 0.5f - ms - c;
    v[1].u = c + 0.5f - s;
    v[1].v = ms + 0.5f - c;
    v[2].u = s + c + 0.5f;
    v[2].v = ms + c + 0.5f;
    v[3].u = 0.5f - c + s;
    v[3].v = 0.5f - ms + c;
}

// Draws the glow, which always faces the camera, and from the front side two flares turned against each other by an
// angle that depends on the direction to the lamp; their brightness is cos ^ exponent * scale + bias.
// `R` and `U` must be scaled with `*=` for the match.
// FUNCTION: RALLYTROPHY 0x46f360
// History: analysis/history/city_light.md
void CityLight::Render(RenderDevice* device, Camera* camera)
{
    Vec3 d;
    d = Position();
    d -= camera->world.translation();
    float nearF = camera->nearPlane;
    float forwardDistance = d.Dot(camera->Forward());
    if (forwardDistance <= nearF) {
        return;
    }
    const float* m = device->GetViewMatrix();
    float depth = ViewDepth(m, Position()) - size;
    float n = camera->nearPlane;
    if (*(int*)&depth <= *(int*)&n) {
        depth = n;
    }
    d *= 1.0f / d.Length();
    SceneVertex quad[4];
    Vec3 c = Position();
    c -= d * 1.0f;
    for (int i = 0; i < 4; i++) {
        quad[i].normal = Forward();
        quad[i].v2 = quad[i].u2 = 0;
        quad[i].position = c;
        quad[i].color = -1;
    }
    quad[0].u = quad[3].u = quad[0].v = quad[1].v = 0;
    quad[1].u = quad[2].u = quad[2].v = quad[3].v = 1.0f;
    Vec3 R = camera->Right();
    Vec3 U = camera->Up();
    R *= size;
    U *= size;
    quad[0].position -= R;
    quad[0].position += U;
    quad[1].position += R;
    quad[1].position += U;
    quad[2].position += R;
    quad[2].position -= U;
    quad[3].position -= R;
    quad[3].position -= U;
    device->DrawQuad(quad, glow, depth);
    float f = Forward().Dot(-d);
    if (*(unsigned*)&f & 0x80000000) {
        return;
    }
    if (*(int*)&f < 0) {
        f = 0;
    } else if (*(int*)&f > 0x3f800000) {
        f = 1.0f;
    }
    float e = exponent;
    float a = (float)pow(f, e) * scale + bias;
    if (*(int*)&a < 0) {
        a = 0;
    } else if (*(int*)&a > 0x3f800000) {
        a = 1.0f;
    }
    if (a <= 0.001f) {
        return;
    }
    c = Position();
    int v = FloatToInt(a * 255.0f) & 0xff;
    DWORD col = (v << 8) | v;
    col = col | (col << 16);
    for (int j = 0; j < 4; j++) {
        quad[j].position = c;
        quad[j].position += corner[j];
    }
    quad[0].color = col;
    quad[1].color = col;
    quad[2].color = col;
    quad[3].color = col;
    float rightAngle = d.Dot(camera->Right()) * 0.7f;
    float upAngle = d.Dot(camera->Up()) * 0.7f;
    float ang = (rightAngle + upAngle) * 3.1415927f;
    float cs = (float)cos(ang) * 0.5f;
    float sn = (float)sin(ang) * 0.5f;
    float nsn = -sn;
    FlareUV(quad, cs, sn, nsn);
    device->DrawQuad(quad, flare, depth);
    sn = -sn;
    nsn = -nsn;
    FlareUV(quad, cs, sn, nsn);
    device->DrawQuad(quad, flare, depth);
}


// FUNCTION: RALLYTROPHY 0x46fa50
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x46fa70
// SYMBOL: _$E22
