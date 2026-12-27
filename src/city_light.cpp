// CityLight (0x46eec0-0x46fa7f): street-lamp glow and lens flare sprites of the city stages.
// Map: analysis/range-46d830.md section 6.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "car_debris.h"
#include "snow_fall.h"
#include "city_light.h"
#include "scene_object.h"
#include <math.h>

// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"
#include "texture_cache.h"

// fakematch: the volatile stores keep the three translation stores the original overwrites (16 sequential
// load/store pairs, then position x/y on top); a plain copy lets VC6 drop them.
struct ParentMatrix : public SceneTransform {
    ParentMatrix(SceneNode* c) {
        m[0] = c->local.m[0];
        m[1] = c->local.m[1];
        m[2] = c->local.m[2];
        m[3] = c->local.m[3];
        m[4] = c->local.m[4];
        m[5] = c->local.m[5];
        m[6] = c->local.m[6];
        m[7] = c->local.m[7];
        m[8] = c->local.m[8];
        m[9] = c->local.m[9];
        m[10] = c->local.m[10];
        m[11] = c->local.m[11];
        *(volatile float*)&m[12] = c->local.m[12];
        *(volatile float*)&m[13] = c->local.m[13];
        *(volatile float*)&m[14] = c->local.m[14];
        *(volatile float*)&m[15] = c->local.m[15];
        m[12] = c->position.x;
        *(volatile float*)&m[13] = c->position.y;
    }
};

// 2026-12-19 (iteration 276): fakematch: the CityLight's store groups as inline helpers (the inline-helper lever), as the
// exact constructor had them through the Point3 / CullSphere members of the old view. Measured
// on SceneNode: plain stores, Vec3::operator=, SceneBounds::SetOriginSphere (an out-of-line Vec3 assignment here) or a helper
// on the SceneBounds alone move the y store of the position copy or the first flags store (2-38 B); the culling helper needs
// the centre as its own reference (the old CullSphere sub-object began at the centre, 0xb8), the translation copy reads the
// matrix (not translation()) and the clear goes through a float pointer; with all four the constructor is exact.
inline void ClearTriple(float* p) { p[0] = p[1] = p[2] = 0; }
inline void SetCullSphere(SceneBounds& b, Vec3& centre, float r)
{
    b.flags &= ~2;
    centre.x = 0;
    centre.y = 0;
    centre.z = 0;
    b.radius = r;
    b.originRadius = r;
}
inline void EnableCull(SceneBounds& b) { b.flags |= 1; }

// FUNCTION: RALLYTROPHY 0x46eec0
// History: analysis/history/city_light.md
// Every store group is an inline helper above (ClearTriple, SetCullSphere(bounds, centre), EnableCull: tagged there); the
// name copy is a plain std::string assignment. Exact, EH unchanged.
CityLight::CityLight(SceneNode* source, TextureCacheState* loader, Sprite* glowSprite, Sprite* flareSprite)
{
    lightMask = 0;
    name = source->name;
    glow = glowSprite;
    flare = flareSprite;
    local = source->local;
    type = 5;
    local.position = source->position;
    SceneNode* above = source->parent;
    if (above) {
        ParentMatrix tmp(above);
        tmp.m[14] = above->position.z;
        local.Multiply(&tmp);
    }
    position = local.translation();
    ClearTriple(&local.m[12]);
    SetCullSphere(ownBounds, ownBounds.center, 3.0f);
    EnableCull(ownBounds);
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

inline float Dot(const Vec3& a, const Vec3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// The squared length summed (x + z) + y, as Car::PhysicsStep 0x45bc20 does it (x and z squared into locals first).
// fakematch: 2026-12-25 (iteration 361, untagged until now): the order of the sum is for the bytes only; with Vec3::SquaredLength() 12 bytes of Render differ.
inline float SquaredLengthXZY(const Vec3& v)
{
    float a = v.x * v.x;
    float c = v.z * v.z;
    return v.y * v.y + (a + c);
}

// Rotated texture coordinates of the flare quad: the unit square turned by (c, s) about its centre.
// ms by const reference: both calls pass the same caller variable, so `0.5f - ms` is one expression (one CSE temp, one
// slot: the original's [ebp-0x38] in both calls).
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

inline float ViewDepth(const float* m, const Vec3& p)
{
    return p.z * m[10] + p.y * m[6] + m[2] * p.x + m[14];
}

// FUNCTION: RALLYTROPHY 0x46f360
// Exact: R and U are scaled with Vec3::operator*= (`x *= (k = size)` leaves an x87 copy in the scheduling window), and the
// operand ties follow whole-vector and uniform spellings: `quad[i].position = c` in the init loop as in the corner loop,
// FlareUV's last corner written `0.5f - c + s` as the others, `Dot(-d, Forward())` as CarLight::Render.
// History: analysis/history/city_light.md
void CityLight::Render(RenderDevice* device, Camera* camera)
{
    Vec3 d;
    d = Position();
    d -= camera->world.translation();
    float nearF = camera->nearPlane;
    if (Dot(d, camera->Forward()) <= nearF) {
        return;
    }
    const float* m = device->GetViewMatrix();
    float depth = ViewDepth(m, Position()) - size;
    float n = camera->nearPlane;
    if (*(int*)&depth <= *(int*)&n) {
        depth = n;
    }
    float inv;
    // fakematch: 2026-12-25 (iteration 361, untagged until now): the assignment inside the product; `inv = ..; d *= inv` gives 20 differing bytes.
    d.x *= (inv = 1.0f / sqrtf(SquaredLengthXZY(d)));
    d.y = d.y * inv;
    d.z = d.z * inv;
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
    float f = Dot(-d, Forward());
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
    float rightAngle = (d.z * camera->Right().z + d.y * camera->Right().y + d.x * camera->Right().x) * 0.7f;
    float upAngle = (d.z * camera->Up().z + d.y * camera->Up().y + d.x * camera->Up().x) * 0.7f;
    float ang = (rightAngle + upAngle) * 3.1415927f;
    // cos in the spelling of sin below.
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

// Module end: the STL header statics guard and its atexit registration (the stub of this file).

// FUNCTION: RALLYTROPHY 0x46fa50
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x46fa70
// SYMBOL: _$E22
