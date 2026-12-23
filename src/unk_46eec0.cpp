// CityLight (0x46eec0-0x46fa7f): street-lamp glow and lens flare sprites of the city stages.
// Map: analysis/range-46d830.md section 6.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_47b4c0.h"
#include "unk_474c50.h"
#include "unk_46eec0.h"
#include "scene_object.h"
#include <math.h>

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

__forceinline void CopyV(Vec3& d, const Vec3& s)
{
    int x = *(const int*)&s.x, y = *(const int*)&s.y, z = *(const int*)&s.z;
    *(int*)&d.x = x;
    *(int*)&d.y = y;
    *(int*)&d.z = z;
}

// 2026-12-19 (iteration 276): the source is the SceneNode (its local matrix 0x20, position 0x14); the struct below reads
// c->local.m[] where it read c->matrix (LightSource view, include/unk_46eec0.h). Old struct (previous commit bed2c18):
#if 0
// fakematch: the volatile stores keep the three translation stores the original overwrites (16 sequential
// load/store pairs, then position x/y on top); a plain copy lets VC6 drop them.
struct TmpLV : public SceneTransform {
    TmpLV(LightSource* c) {
        m[0] = c->matrix.m[0];
        m[1] = c->matrix.m[1];
        m[2] = c->matrix.m[2];
        m[3] = c->matrix.m[3];
        m[4] = c->matrix.m[4];
        m[5] = c->matrix.m[5];
        m[6] = c->matrix.m[6];
        m[7] = c->matrix.m[7];
        m[8] = c->matrix.m[8];
        m[9] = c->matrix.m[9];
        m[10] = c->matrix.m[10];
        m[11] = c->matrix.m[11];
        *(volatile float*)&m[12] = c->matrix.translation.x;
        *(volatile float*)&m[13] = c->matrix.translation.y;
        *(volatile float*)&m[14] = c->matrix.translation.z;
        *(volatile float*)&m[15] = c->matrix.w;
        m[12] = c->position.x;
        *(volatile float*)&m[13] = c->position.y;
    }
};

#endif
// fakematch: the volatile stores keep the three translation stores the original overwrites (16 sequential
// load/store pairs, then position x/y on top); a plain copy lets VC6 drop them.
struct TmpLV : public SceneTransform {
    TmpLV(SceneNode* c) {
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
// exact constructor had them through the Point3 / CullSphere members of the old view (include/unk_46eec0.h `#if 0`). Measured
// on SceneNode: plain stores, Vec3::operator=, SceneBounds::SetOriginSphere (an out-of-line Vec3 assignment here) or a helper
// on the SceneBounds alone move the y store of the position copy or the first flags store (2-38 B); the culling helper needs
// the centre as its own reference (the old CullSphere sub-object began at the centre, 0xb8), the translation copy reads the
// matrix (not translation()) and the clear goes through a float pointer; with all four the constructor is exact.
inline void CopyTranslation(Vec3& d, const SceneTransform& t) { d.x = t.m[12]; d.y = t.m[13]; d.z = t.m[14]; }
inline void ClearTriple(float* p) { p[0] = p[1] = p[2] = 0; }
inline void SetCullSphere(SceneBounds& b, Vec3& centre, float r)
{
    b.flags &= ~2;
    centre.x = 0;
    centre.y = 0;
    centre.z = 0;
    b.d = r;
    b.e = r;
}
inline void EnableCull(SceneBounds& b) { b.flags |= 1; }

// FUNCTION: RALLYTROPHY 0x46eec0
// Shared `CullSphere bounds` (include/unk_46e880.h); every store group is an inline member of its sub-object
// (position14.Set, matrix.translation.Clear, bounds.SetSphere, bounds.Enable); the double flags store is two RMWs
// through inline helpers taking `BYTE&` (ClearBit/SetBitOn); plain float copies of position14.
// History: analysis/history/unk_46eec0.md
// 2026-12-19 (iteration 276): on the SceneNode (EffectBase / LightSource views retired) the four store groups are the file's
// inline helpers above (CopyTranslation, ClearTriple, SetCullSphere(bounds, centre), EnableCull: tagged there); the name copy is the
// std::string the SceneName stands in for (`name = source->name` through SceneName::operator= puts the source address in edx and
// swaps the glow / flare stores, 25 B). Exact, EH unchanged (the SceneNode members are the base constructor's states).
CityLight::CityLight(SceneNode* source, TextureLoader* loader, Sprite* glowSprite, Sprite* flareSprite)
{
    id = 0;
    // fakematch: SceneName (the std::string stand-in) copied as the string it stands for (see above).
    *(std::string*)&name = *(const std::string*)&source->name;
    const SceneTransform* sm = &source->local;
    glow = glowSprite;
    flare = flareSprite;
    local = *sm;
    local.m[12] = source->position.x;
    // fakematch: the int copy of y and the volatile kind store pin `kind = 5` between the y load and store
    // (plain forms or Point3::Set move it and flip a corner fld/fadd order, 6-38 B).
    int ty = *(int*)&source->position.y;
    *(volatile int*)&type = 5;
    *(int*)&local.m[13] = ty;
    local.m[14] = source->position.z;
    SceneNode* above = source->parent;
    if (above) {
        TmpLV tmp(above);
        tmp.m[14] = above->position.z;
        local.Multiply(&tmp);
    }
    CopyTranslation(position, local);
    ClearTriple(&local.m[12]);
    SetCullSphere(boundsA, boundsA.c, 3.0f);
    EnableCull(boundsA);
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
    ScenePoint up = *(ScenePoint*)&local.m[4];
    ScenePoint right = *(ScenePoint*)&local.m[0];
    corner[0] = up * -0.75f;
    corner[3] = up * -0.75f;
    corner[1] = up * 0.75f;
    corner[2] = up * 0.75f;
    corner[0] += right * 1.5f;
    corner[1] += right * 1.5f;
    corner[2] -= right * 1.5f;
    corner[3] -= right * 1.5f;
}

// 2026-12-19 (iteration 276): the constructor on the SceneNode (kind / unk8 = type / id, matrix = local, position14 = position,
// bounds = boundsA's c / d / e / flags, Name() = name, the source's child = its parent). Old definition (previous commit bed2c18):
#if 0
CityLight::CityLight(LightSource* source, TextureLoader* loader, Sprite* glowSprite, Sprite* flareSprite)
{
    unk8 = 0;
    Name() = source->Name();
    const LightMatrix* sm = &source->matrix;
    glow = glowSprite;
    flare = flareSprite;
    matrix = *sm;
    matrix.translation.x = source->position.x;
    // fakematch: the int copy of y and the volatile kind store pin `kind = 5` between the y load and store
    // (plain forms or Point3::Set move it and flip a corner fld/fadd order, 6-38 B).
    int ty = *(int*)&source->position.y;
    *(volatile int*)&kind = 5;
    *(int*)&matrix.translation.y = ty;
    matrix.translation.z = source->position.z;
    LightSource* child = source->child;
    if (child) {
        TmpLV tmp(child);
        tmp.m[14] = child->position.z;
        ((SceneTransform*)&matrix)->Multiply(&tmp);
    }
    position14.Set(matrix.translation);
    matrix.translation.Clear();
    bounds.SetSphere(3.0f);
    bounds.Enable();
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
    ScenePoint up = *(ScenePoint*)&matrix.m[4];
    ScenePoint right = *(ScenePoint*)&matrix.m[0];
    corner[0] = up * -0.75f;
    corner[3] = up * -0.75f;
    corner[1] = up * 0.75f;
    corner[2] = up * 0.75f;
    corner[0] += right * 1.5f;
    corner[1] += right * 1.5f;
    corner[2] -= right * 1.5f;
    corner[3] -= right * 1.5f;
}
#endif

// FUNCTION: RALLYTROPHY 0x46f2e0
// SYMBOL: ??_GCityLight@@UAEPAXI@Z
typedef void Generated_46f2e0();

// FUNCTION: RALLYTROPHY 0x46f300
CityLight::~CityLight()
{
}

#if 0 // 2026-12-22 (iteration 293): no user left (Render scales U in place). Old lines (commit 9d51646):
inline void ScaleVec(Vec3& v, float k)
{
    v.x = k * v.x;
    v.y = v.y * k;
    v.z = v.z * k;
}
#endif

// 2026-12-22 (iteration 310): scales R and U in Render (`R.x *= (s = size)` left an x87 copy entry in the scheduling window for each).
inline void ScaleVec(Vec3& v, const float& s)
{
    float k = s;
    v.x *= k;
    v.y *= k;
    v.z *= k;
}

inline float Dot(const Vec3& a, const Vec3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// 2026-12-22 (iteration 293): the length summed x, z, y as statements (the original's order and association in Render's normalise;
// the squared sum is the exact sibling 0x4a0420's `float sq = dir.x * dir.x; sq += dir.z * dir.z; sq += dir.y * dir.y;`, src/unk_49fee0.cpp).
#if 0 // 2026-12-22 (iteration 294): no user left (Render's normalise takes the sqrt of SquaredLengthXZY). Old lines (commit c36370d):
inline float LengthXZY(const Vec3& v)
{
    float sq = v.x * v.x;
    sq += v.z * v.z;
    sq += v.y * v.y;
    return (float)sqrt(sq);
}
#endif

// 2026-12-22 (iteration 294): the squared length in the spelling of the exact sibling Car::PhysicsStep 0x45bc20 (src/unk_45ad10.cpp,
// W5_LengthSqN: x and z squared into locals, then y * y + (x + z)); the same sum, (x + z) + y, as LengthXZY above (x87check: 0 regrouped).
inline float SquaredLengthXZY(const Vec3& v)
{
    float a = v.x * v.x;
    float c = v.z * v.z;
    return v.y * v.y + (a + c);
}

// Rotated texture coordinates of the flare quad: the unit square turned by (c, s) about its centre.
// 2026-12-19 (iteration 275): ms by const reference: both calls pass the same caller variable, so `0.5f - ms` is one
// expression (one CSE temp, one slot: the original's [ebp-0x38] in both calls). Old line:
#if 0
inline void FlareUV(EffectVertex* v, float c, const float& s, float ms)
#endif
inline void FlareUV(EffectVertex* v, float c, const float& s, const float& ms)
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
// 2026-12-22 (iteration 310): exact (was 1767 / 48). The scheduling window before the first DrawQuad ended two entries early: each `x *= (k = size)` left an x87 copy (op 162) that
// takes a place among the 81 entries and makes no code; ScaleVec for both R and U leaves none. The operand ties that then flipped follow whole-vector and uniform
// spellings: `quad[i].position = c` in the init loop as in the corner loop, FlareUV's last corner written `0.5f - c + s` as the others, `Dot(-d, Forward())` as CarLight::Render.
// Previous lines: commit 5acfd786.
// History: analysis/history/unk_46eec0.md
void CityLight::Render(RenderDevice* device, Camera* camera)
{
    Vec3 d;
    // 2026-12-19 (iteration 276): Position() / Forward() are the SceneNode world translation / row 2 (were the view's position / axis).
#if 0 // old lines (previous commit bed2c18):
    d.x = position.x;
    d.y = position.y;
    d.z = position.z;
#endif
#if 0 // 2026-12-22 (iteration 293): d is built and tested through Vec3 operations, so its fields are first named at the normalise
      // (NOTES "Iteration 293 (VC6 x87 operand order)"). Old lines (commit 9d51646):
    d.x = Position().x;
    d.y = Position().y;
    d.z = Position().z;
    d -= camera->world.translation();
    float nearF = camera->nearPlane;
    if (d.x * camera->Forward().x + d.y * camera->Forward().y + d.z * camera->Forward().z <= nearF) {
        return;
    }
#endif
    d = Position();
    d -= camera->world.translation();
    float nearF = camera->nearPlane;
    if (Dot(d, camera->Forward()) <= nearF) {
        return;
    }
    const float* m = device->GetViewMatrix();
    // 2026-12-19 (iteration 276): Position() / Forward() are the SceneNode world translation / row 2 (were the view's position / axis).
#if 0 // old lines (previous commit bed2c18):
    float depth = ViewDepth(m, *(Vec3*)&position) - size;
#endif
    float depth = ViewDepth(m, Position()) - size;
    float n = camera->nearPlane;
    if (*(int*)&depth <= *(int*)&n) {
        depth = n;
    }
#if 0 // 2026-12-18 (iteration 263): ls was a one-use temp. Old lines:
    float ls = (d.x * d.x + d.z * d.z) + d.y * d.y;
    float inv = 1.0f / (float)sqrt(ls);
#endif
#if 0 // 2026-12-19 (iteration 275): the squared length as statements, the spelling of the exact sibling 0x4a0420
      // (src/unk_49fee0.cpp: `float sq = dir.x * dir.x; sq += dir.z * dir.z; sq += dir.y * dir.y;`); it loads x, z, y as
      // the original. Old line:
    float inv = 1.0f / (float)sqrt((d.x * d.x + d.z * d.z) + d.y * d.y);
#endif
#if 0 // 2026-12-22 (iteration 293): the normalise in the exact sibling Car::PhysicsStep 0x45bc20's spelling (src/unk_45ad10.cpp,
      // `vel.x *= (inv = 1.0f / ..); vel.y = vel.y * inv; vel.z = vel.z * inv;`) over LengthXZY(d). Old lines (commit 9d51646):
    float sq = d.x * d.x;
    sq += d.z * d.z;
    sq += d.y * d.y;
    float inv = 1.0f / (float)sqrt(sq);
    d.x = inv * d.x;
    d.y = d.y * inv;
    d.z = d.z * inv;
#endif
    float inv;
#if 0 // 2026-12-22 (iteration 294): the normalise line of the exact sibling Car::PhysicsStep 0x45bc20 (`vel.x *= (inv = 1.0f / (float)sqrt(
      // W5_LengthSqN(vel)));`): the sq sum's faddp now sits after the quad constructor's last push as in the original. Old line (commit c36370d):
    d.x *= (inv = 1.0f / LengthXZY(d));
#endif
    // 2026-12-22 (iteration 309): sqrtf, and Dot(Forward(), -d) at the flare test below (together 68 -> 48 differing, 1767 B; neither
    // alone). Previous lines: commit ce65cf7e.
    d.x *= (inv = 1.0f / sqrtf(SquaredLengthXZY(d)));
    d.y = d.y * inv;
    d.z = d.z * inv;
    EffectVertex quad[4];
    // 2026-12-19 (iteration 276): Position() / Forward() are the SceneNode world translation / row 2 (were the view's position / axis).
#if 0 // old lines (previous commit bed2c18):
    Vec3 c = *(Vec3*)&position;
#endif
    Vec3 c = Position();
    c -= d * 1.0f;
    for (int i = 0; i < 4; i++) {
        // 2026-12-19 (iteration 276): Position() / Forward() are the SceneNode world translation / row 2 (were the view's position / axis).
#if 0 // old lines (previous commit bed2c18):
        quad[i].normal.x = axis.x;
        quad[i].normal.y = axis.y;
        quad[i].normal.z = axis.z;
#endif
        quad[i].normal = Forward();
        quad[i].v2 = quad[i].u2 = 0;
        quad[i].position = c;
        quad[i].color = -1;
    }
    quad[0].u = quad[3].u = quad[0].v = quad[1].v = 0;
    quad[1].u = quad[2].u = quad[2].v = quad[3].v = 1.0f;
    // 2026-12-15 (iteration 236): interim view: the axes as direct Vec3 members of the camera (CameraAxes, include/view_object.h: with
    // camera->Right() / Up() 1209 instead of 1208 differing bytes); was `camera->right` / `camera->up` of the retired Camera field view.
#if 0 // 2026-12-20 (iteration 283): the camera's own row accessors (Camera::Right / Up, SceneTransform::Row); CameraAxes is retired.
      // Old lines (6fad110):
    Vec3 R = ((CameraAxes*)camera)->right;
    Vec3 U = ((CameraAxes*)camera)->up;
#endif
    Vec3 R = camera->Right();
    Vec3 U = camera->Up();
#if 0 // 2026-12-22 (iteration 293): the scale in the same spelling as the normalise above (Car::PhysicsStep 0x45bc20's). Old lines
      // (commit 9d51646):
    float s = size;
    R.x = s * R.x;
    R.y *= s;
    R.z *= s;
#endif
#if 0 // 2026-12-22 (iteration 293): U scaled in the same spelling as R (its own `size` read, held on the x87 stack as in the original).
      // Old line (commit 9d51646):
    ScaleVec(U, size);
#endif
    // 2026-12-22 (iteration 310): both through ScaleVec. Previous lines: commit 5acfd786.
    ScaleVec(R, size);
    ScaleVec(U, size);
    quad[0].position -= R;
    quad[0].position += U;
    quad[1].position += R;
    quad[1].position += U;
    quad[2].position += R;
    quad[2].position -= U;
    quad[3].position -= R;
    quad[3].position -= U;
    device->DrawQuad(quad, glow, depth);
    // 2026-12-19 (iteration 276): Position() / Forward() are the SceneNode world translation / row 2 (were the view's position / axis).
#if 0 // old lines (previous commit bed2c18):
    float f = Dot(*(Vec3*)&axis, -d);
#endif
#if 0 // 2026-12-22 (iteration 294): the arguments in the order of the exact sibling CarLight::Render 0x46ea20 (`float t = Dot(-v, Forward());`,
      // src/unk_46e880.cpp): the x term now loads the -d temporary first as in the original. Old line (commit c36370d):
    float f = Dot(Forward(), -d);
#endif
    // 2026-12-22 (iteration 310): CarLight's argument order again.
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
#if 0 // 2026-12-22 (iteration 294): a clamped as f is (the same two tests), then one return below 0.001: in the original a < 0 jumps
      // straight to that return's cleanup block (VC6 threads the stored 0 into the 0.001 test), not to the function end; the same
      // behaviour (a < 0 and a <= 0.001 return, a > 1 becomes 1). The block below was nested under this if, one level deeper.
      // Old lines (commit c36370d):
    if (*(int*)&a >= 0) {
        if (*(int*)&a > 0x3f800000) {
            a = 1.0f;
        } else if (a <= 0.001f) {
        return;
        }
#endif
    if (*(int*)&a < 0) {
        a = 0;
    } else if (*(int*)&a > 0x3f800000) {
        a = 1.0f;
    }
    if (a <= 0.001f) {
        return;
    }
        // 2026-12-19 (iteration 276): Position() / Forward() are the SceneNode world translation / row 2 (were the view's position / axis).
#if 0 // old lines (previous commit bed2c18):
        c = *(Vec3*)&position;
#endif
    c = Position();
    int v = FloatToInt(a * 255.0f) & 0xff;
    DWORD col = (v << 8) | v;
    col = col | (col << 16);
    for (int j = 0; j < 4; j++) {
#if 0 // 2026-12-22 (iteration 294): the centre copied as one Vec3 (operator=): the loop's corner fld now follows the x store as in
      // the original. Old lines (commit c36370d):
        quad[j].position.x = c.x;
        quad[j].position.y = c.y;
        quad[j].position.z = c.z;
#endif
        quad[j].position = c;
        quad[j].position += corner[j];
    }
    quad[0].color = col;
    quad[1].color = col;
    quad[2].color = col;
    quad[3].color = col;
    float rightAngle = (d.z * camera->Right().z + d.y * camera->Right().y + d.x * camera->Right().x) * 0.7f;
    float upAngle = (d.z * camera->Up().z + d.y * camera->Up().y + d.x * camera->Up().x) * 0.7f;
    float ang = rightAngle + upAngle;
    ang = ang * 3.1415927f;
#if 0 // 2026-12-17 (iteration 256, math-level sweep): cosf 1208 -> 1204 differing. Old line:
        float cs = (float)cos(ang) * 0.5f;
#endif
    // 2026-12-22 (iteration 308): cos in the spelling of sin below (82 -> 68 differing, 1767 B). Previous line (`float cs = cosf(ang) * 0.5f;`):
    // commit a913c86d.
    float cs = (float)cos(ang) * 0.5f;
    float sn = (float)sin(ang) * 0.5f;
    float nsn = -sn;
    FlareUV(quad, cs, sn, nsn);
    device->DrawQuad(quad, flare, depth);
#if 0 // 2026-12-19 (iteration 275): the second flare turns the other way through the same two variables (the original
      // spills -sn twice before the first DrawQuad: A = the new sn, B = nsn, and negates B for the second call). Old line:
        FlareUV(quad, cs, -sn, -nsn);
#endif
    sn = -sn;
    nsn = -nsn;
    FlareUV(quad, cs, sn, nsn);
    device->DrawQuad(quad, flare, depth);
}

// Module end: the STL header statics guard and its atexit registration (the stub of this file).

// FUNCTION: RALLYTROPHY 0x46fa50
// SYMBOL: _$E23
typedef void Generated_46fa50();

// FUNCTION: RALLYTROPHY 0x46fa70
// SYMBOL: _$E22
typedef void Generated_46fa70();
