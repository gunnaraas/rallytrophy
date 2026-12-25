// Sky (0x4758b0-0x47648f): cloud/sky layers of a Stage (Stage+0x6ac, 0xf70 bytes).
// Formerly src/unk_4758b0.cpp.
// Map: analysis/range-4741a0.md.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "sky.h"
#include "trace_ray.h"
#include <math.h>

// 2026-12-24 (iteration 342): the fun_00... declarations (and their linker aliases) that nothing used are gone. Previous lines: commit 1c250117.

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"
#include "texture_cache.h"

// A matrix with an empty constructor over a base that has one: VC6 leaves the constructor and the implicit destructor out of line in the static
// initialisers of the instance at 0x561b08, which jump to them (0x490ad0 / 0x402c90, folded with the other empty functions).
// 2026-12-25 (iteration 355): SkyMatrix was the SceneTransform. Previous lines: commit de751bd2.

#include "trace_ray.h"             // TraceRay

// A file-static 4x4 matrix (0x561b08) the constructor resets to identity.
static SceneTransform s_skyMatrix;

// Static initialisers of the file-static matrix s_skyMatrix (0x561b08): wrapper, constructor thunk,
// atexit registration and destructor thunk.

// FUNCTION: RALLYTROPHY 0x4758b0
// SYMBOL: _$E21

// FUNCTION: RALLYTROPHY 0x4758c0
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x4758d0
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x4758e0
// SYMBOL: _$E19

// 2026-12-14 (iteration 187): chained stores written in ascending index order; the chain stores right to left, so the
// original's first store per group is the highest index (reloccheck consistency finding).
// FUNCTION: RALLYTROPHY 0x4758f0
Sky::Sky()
{
    layerCount = 0;
    direction.x = direction.y = direction.z = 0.0f;
    hasBase = 0;
    visibility = 0.0f;
    s_skyMatrix.m[1] = s_skyMatrix.m[2] = s_skyMatrix.m[3] = 0.0f;
    s_skyMatrix.m[4] = s_skyMatrix.m[6] = s_skyMatrix.m[7] = 0.0f;
    s_skyMatrix.m[8] = s_skyMatrix.m[9] = s_skyMatrix.m[11] = 0.0f;
    s_skyMatrix.m[12] = s_skyMatrix.m[13] = s_skyMatrix.m[14] = 0.0f;
    scale = 0.1f;
    s_skyMatrix.m[0] = s_skyMatrix.m[5] = s_skyMatrix.m[10] = s_skyMatrix.m[15] = 1.0f;
}

// FUNCTION: RALLYTROPHY 0x4759f0
// SYMBOL: ??0SkyLayer@@QAE@XZ
// Compiler-generated: the layer constructor the EH vector iterator calls (Sprite ctor, returns this).

// FUNCTION: RALLYTROPHY 0x475a00
// SYMBOL: ??1SkyLayer@@QAE@XZ
// Compiler-generated: the layer destructor (jumps to ~Sprite).

// FUNCTION: RALLYTROPHY 0x475a10
Sky::~Sky()
{
}

// FUNCTION: RALLYTROPHY 0x475a70
void Sky::SetBase(const char* path, TextureCacheState* loader, float scale_)
{
    scale = scale_;
    base.texture = loader->Load(path, 0x840);
    base.emissive[0] = 0.0f;
    base.emissive[1] = 0.0f;
    base.emissive[2] = 0.0f;
    base.emissive[3] = 0.0f;
    base.diffuse[0] = 0.0f;
    base.diffuse[1] = 0.0f;
    base.diffuse[2] = 0.0f;
    base.diffuse[3] = 0.0f;
    base.flags = 2;
    base.ambient[0] = 0.0f;
    base.ambient[1] = 0.0f;
    base.ambient[2] = 0.0f;
    base.ambient[3] = 0.0f;
    base.srcBlend = 5;
    base.destBlend = 2;
    base.materialSources = 0xf;
    base.colorOp = 2;
    base.alphaOp = 1;
    hasBase = 1;
}

// The render-state words of a sprite from +0x10 (unk10, unk14, unk18, ...).
// 2026-12-25 (iteration 361): plain inline, __forceinline was not needed (also Normalize, Length3). Previous lines: commit a957b479.
static inline int* SpriteStates(Sprite* s)
{
    return &s->unk10;
}

// original: FUN_00475b20
// FUNCTION: RALLYTROPHY 0x475b20
// The five parameters are an indexable SkyParams (operator float*): the pointer-derived store keeps source order
// and the layerCount reload after it.
// History: analysis/history/sky.md
void Sky::AddLayer(const char* path, TextureCacheState* loader, float p0, float p1, float p2, float p3, float p4)
{
    SkyLayer& layer = layers[layerCount];
    layer.srcBlend = 5;
    layer.destBlend = 2;
    layer.unk14 = 1;
    layer.unk10 = 0;
    layer.flags = 2;
    layer.texture = loader->Load(path, 0x840);
    layer.emissive[0] = 0.0f;
    layer.emissive[1] = 0.0f;
    layer.emissive[2] = 0.0f;
    layer.emissive[3] = 0.0f;
    layer.diffuse[0] = 0.0f;
    layer.diffuse[1] = 0.0f;
    layer.diffuse[2] = 0.0f;
    layer.diffuse[3] = 0.0f;
    layer.ambient[0] = 0.0f;
    layer.ambient[1] = 0.0f;
    layer.ambient[2] = 0.0f;
    layer.ambient[3] = 0.0f;
    layer.materialSources = 0xf;
    layer.colorOp = 4;
    layer.alphaOp = 1;
    // 2026-12-25 (iteration 358): the word at 0x18 is srcBlend. `layer.srcBlend = 2;` (also through a Sprite& or a setter) lets the first parameter store go ahead: 35 bytes.
    SpriteStates(&layer)[2] = 2; // unk18; fakematch: pins it ahead of the parameter stores (see above)
    layer.params[SkyParams::Scale] = p0;
    layer.params[SkyParams::AlphaExponent] = p1;
    layer.params[SkyParams::OffsetGain] = p2;
    layer.params[SkyParams::Parallax] = p3;
    layer.params[SkyParams::RotationGain] = p4;
    layerCount++;
}

extern const float kEight; // 0x4e2048 (8.0f)

#define kHalfPi 1.5707964f  // 0x4e1b28
// FUNCTION: RALLYTROPHY 0x475c00
void Sky::Render(RenderDevice* device, Camera* camera)
{
    if (!hasBase) {
        return;
    }
    Vec4 clip;
    device->ResetWorldMatrix(1);
    Vec3 point = direction + camera->world.translation();
    device->ProjectPoint(&clip, point);
    if (clip.z <= 0.0f) {
        return;
    }
    device->ClipToScreen(&clip);
    int iw = device->m_width;
    float w = (float)iw;
    int ih = device->m_height;
    float h = (float)ih;
    float k = kHalfPi / (camera->fov) * w;
    float y = g_renderDevice->GetAspect() * w;
    int vx, vy, vw, vh;
    g_renderDevice->GetViewport(&vx, &vy, &vw, &vh);
    float ar = w / h;
    y = (float)vw / vh / ar * y;
    float hx = k * scale * 0.5f;
    float hy = y * scale * 0.5f;
    float left = clip.x - hx;
    float right = clip.x + hx;
    float top = clip.y - hy;
    float bottom = clip.y + hy;
    float maxX = w + 10.0f;
    float maxY = h + 10.0f;
    if (right < -10.0f || left > maxX || bottom < -10.0f || top > maxY) {
        return;
    }
    device->SetMaterial(&base);
    Color color(0xffffffff);
    Vec2 quad[4];
    quad[0].x = left;
    quad[0].y = top;
    quad[1].x = right;
    quad[1].y = top;
    quad[2].x = right;
    quad[2].y = bottom;
    quad[3].x = left;
    quad[3].y = bottom;
    device->DrawRect(quad, color, 1.0f, 1.0f);
}

// Scales v to unit length.
// 2026-12-17 (iteration 257): Sky::Update's normalisation of the projected sun position; through the reference the
// n.y product loads n.y first (`fld n.y; fmul inv`), as in the original (inline, the n.y operands were swapped).
static inline void Normalize(Vec3& v)
{
    // 2026-12-22 (iteration 305): sqrtf (previous lines: commit 7e984d50).
    // fakematch: 2026-12-25 (iteration 361, untagged until now): the z, x, y order of the sum and the two locals; `v *= 1.0f / sqrtf(v.SquaredLength())` gives 1419 bytes instead of 1441.
    float len = sqrtf(v.z * v.z + v.x * v.x + v.y * v.y);
    float inv = 1.0f / len;
    v *= inv;
}

// 2026-12-25 (iteration 361): GroupedLength is gone, nothing called it (same bytes). Previous lines: commit a957b479.

// 2026-12-23 (iteration 329): Length3, the helper of the exact Stage::UpdateAnimal (src/unk_416f30.cpp), for GroupedLength(r - q) above: the
// original loads z, y, x and sums (x*x + y*y) + z*z. Previous lines: commit d1a538c5.
// fakematch: 2026-12-25 (iteration 361, untagged until now): the three locals set the order of the loads; with Vec3::Length() Update is 1424 bytes instead of 1441.
static inline float Length3(const Vec3& v)
{
    float c = v.z, b = v.y, a = v.x;
    return (float)sqrt(a * a + b * b + c * c);
}

// FUNCTION: RALLYTROPHY 0x475eb0
// Updates the sky for the camera and draws the lens flare sprites of the sun when the line of sight to it is free.
// 2026-12-23 (iteration 329): EXACT (49 -> 0 of 1441), 30 variants in this iteration. Read from the diff: the length sum is Length3 with its result
// held in a local (56 -> 38 differing lines). Found by trying on top of it: the lead of iteration 257 (v reused for the y half extent) with
// (float)cos beside sinf; neither gives 0 without the other. Both are tagged fakematch below.
// History: analysis/history/sky.md
void Sky::Update(RenderDevice* device, Camera* camera, DrawContext* world, float dt)
{
    int hasLens = camera->hasPrevious;
    float prev = visibility;
    visibility = 0.0f;
    Vec4 clip;
    if (layerCount == 0) {
        return;
    }
    device->ResetWorldMatrix(1);
#if 0 // 2026-12-17 (iteration 257): renamed point -> sun (the projected sun position). VC6 breaks the equal-weight frame tie
      // between this local and d by the names (pos/point/zz/dir keep it swapped, p/sun give the original's slots). Old lines:
    Vec3 point = direction + camera->world.translation();
    device->ProjectPoint(&clip, point);
#endif
    Vec3 sun = direction + camera->world.translation();
    device->ProjectPoint(&clip, sun);
    if (clip.z <= 0.0f) {
        return;
    }
    Vec3 n(clip.x, clip.y, clip.w);
#if 0 // 2026-12-17 (iteration 257): the file-local Normalize helper (n.y operand order). Old lines:
    float len = (float)sqrt(n.z * n.z + n.x * n.x + n.y * n.y);
    float inv = 1.0f / len;
    n.x = inv * n.x;
    n.y = n.y * inv;
    n.z = inv * n.z;
#endif
    Normalize(n);
    device->ClipToScreen(&clip);
    int iw = device->m_width;
    float w = (float)iw;
    int ih = device->m_height;
    float h = (float)ih;
    Vec2 half(w * 0.5f, h * 0.5f);
    Vec2 corner;
    corner.x = clip.x - half.x;
    corner.y = clip.y - half.y;
#if 0 // 2026-12-17 (iteration 256, math-level sweep): back to (float)fabs (fabsf spills): 1443 -> 1441 B (= original), 786 -> 79 differing. Old line:
    float a = fabsf(n.z);
#endif
    float a = (float)fabs(n.z);
    Vec3 q = camera->world.translation();
    Vec3 r = q + direction;
    Vec3 d = r - q;
#if 0 // 2026-12-20 (iteration 280): behaviour fix, the original's (x*x + y*y) + z*z (GroupedLength above). Old line:
    float sc = 150.0f / (r - q).Length();
#endif
    // 2026-12-23 (iteration 329): the length is a value of its own: the original divides by st(1) and pops it afterwards (fstp st(0)). Previous lines: commit d1a538c5.
    float length = Length3(r - q);
    float sc = 150.0f / length;
    r = q + sc * d;
    float hit = TraceRay(world, &q, &r);
    float t = 1.0f - hit;
    if (hasLens && t < prev) {
        float lim = prev - kEight * dt;
        if (t < lim) {
            t = lim;
        }
    }
    visibility = t;
    if (t <= 0.0f) {
        return;
    }
    float g = 1.0f - a;
    device->EnableLights(0);
    prev = kHalfPi / (camera->fov) * w;
    float y = g_renderDevice->GetAspect() * prev;
#if 0 // 2026-12-17 (iteration 257): vw/vh renamed wide/high: the same name-keyed frame tie (vw/vh, width/height, viewW/viewH,
      // screenW/screenH, portW/portH, cx/cy, w0/h0 keep the two slots swapped; wide/high give the original's). Old lines:
    int vx, vy, vw, vh;
    ((SkyDevice*)DAT_0056b0ac)->GetViewport(&vx, &vy, &vw, &vh);
    float ar = w / h;
    y = (float)vw / vh / ar * y;
#endif
    int vx, vy, wide, high;
    g_renderDevice->GetViewport(&vx, &vy, &wide, &high);
    float ar = w / h;
    y = (float)wide / high / ar * y;
    float px = clip.x / w;
    float py = clip.y / h;
    float phase = (px + py) * 3.1415927f;
    Vec2 quad[4];
    int last = layerCount - 1;
    if (!(g_detail.effects && g_detail.reflections) && last > 1) {
        last = 1;
    }
    Color color;
    color.value = 0xffffffff;
    for (int i = last; i >= 0; i--) {
        SkyLayer* l = &layers[i];
        float e = l->params[SkyParams::AlphaExponent];
        float v = (float)pow(a, e) * t * 255.0f;
        int c = FloatToInt(v);
        color.a = color.b = color.g = color.r = (BYTE)c;
        if ((BYTE)c <= 2) {
            continue;
        }
        float s = (g * l->params[SkyParams::OffsetGain] + 1.0f) * l->params[SkyParams::Scale] * 0.5f;
        // tx stays on the x87 stack across cos/sin, so it is a double.
        // fakematch: 2026-12-25 (iteration 361, untagged until now): a double only for the bytes; as a float 403 bytes differ.
        double tx = s * prev;
        // 2026-12-17 (iteration 257 merge): reusing v for the y half-extent (`v = y * s`, A.y/B.y reading v) gives the original's
        // loop frame (55 -> 41 before the renames) but was NOT merged: a variable reused for a second meaning only for bytes is
        // steering (as iteration 143's `s *= y`), allowed only once the function goes exact. Variant kept in NOTES iteration 257.
        // fakematch: 2026-12-23 (iteration 329): v holds the y half extent from here on (was `float ty = y * s;`). One variable for both values has
        // the references that put it in the original's slot [ebp+0x10], with y at +0x14 and cs at -0x14. Previous lines: commit d1a538c5.
        v = y * s;
        Vec2 P;
        P.x = corner.x * l->params[SkyParams::Parallax] + half.x;
        P.y = corner.y * l->params[SkyParams::Parallax] + half.y;
        float ang = phase * l->params[SkyParams::RotationGain];
#if 0 // 2026-12-17 (iteration 256, math-level sweep): cosf: 79 -> 62 differing. Old line:
        float cs = (float)cos(ang);
#endif
        // fakematch: 2026-12-23 (iteration 329): (float)cos beside sinf (was cosf): one entry fewer in the scheduling window of the four quad
        // corners. cosf / sinf leaves 10 differing lines, (float)cos / (float)sin 14. Previous lines: commit d1a538c5.
        float cs = (float)cos(ang);
#if 0 // 2026-12-17 (iteration 256, math-level sweep): sinf: 62 -> 57 differing. Old line:
        float sn = (float)sin(ang);
#endif
        float sn = sinf(ang);
        Vec2 A, B;
        A.x = cs * tx;
        A.y = sn * v;
        B.x = -(sn * tx);
        B.y = cs * v;
        quad[0] = P - A - B;
        quad[1] = P + A - B;
        quad[2] = P + A + B;
        quad[3] = P - A + B;
        device->SetMaterial(l);
        device->DrawRect(quad, color, 1.0f, 1.0f);
    }
}

// Module end: the STL header statics guard and its atexit registration (the stub of this file).

// FUNCTION: RALLYTROPHY 0x476460
// SYMBOL: _$E28

// FUNCTION: RALLYTROPHY 0x476480
// SYMBOL: _$E27

// Behind their use, as the other constants of this kind (kTwoPi, effect.cpp).
extern const float kEight = 8.0f;  // 0x4e2048

// FUNCTION: RALLYTROPHY 0x476490
// SYMBOL: ??HVec2@@QBE?AV0@ABV0@@Z
// 2026-12-24 (iteration 344): an inline member of include/vec2.h, never expanded (it returns or takes a class with a destructor by value, which VC6 does not
// inline under /GX): emitted behind the ctype guard of this unit, the first that calls it. Previous lines: commit ae1c7ca7 (src/unk_476490.cpp).
