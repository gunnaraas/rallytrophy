// Sky (0x4758b0-0x47648f): the picture of the sun and the lens flare rings of a Stage (Stage+0x6ac, 0xf70 bytes).
// Map: analysis/range-4741a0.md.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "sky.h"
#include "trace_ray.h"
#include <math.h>

#include "float_to_int.h"
#include "texture_cache.h"

// A matrix with an empty constructor over a base that has one: VC6 leaves the constructor and the implicit destructor out of line in the static
// initialisers of the instance at 0x561b08, which jump to them (0x490ad0 / 0x402c90, folded with the other empty functions).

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

// Chained stores written in ascending index order; the chain stores right to left, so the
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
// Loads the picture of the sun's glow.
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

// FUNCTION: RALLYTROPHY 0x475b20
// Adds one ring of the lens flare. p0: size, p1: exponent of the alpha, p2: gain of the offset, p3: parallax, p4: gain of the rotation.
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
    layer.srcBlend = 2;
    layer.SetParam(SkyLayer::Scale, p0);
    layer.SetParam(SkyLayer::AlphaExponent, p1);
    layer.SetParam(SkyLayer::OffsetGain, p2);
    layer.SetParam(SkyLayer::Parallax, p3);
    layer.SetParam(SkyLayer::RotationGain, p4);
    layerCount++;
}

extern const float kEight; // 0x4e2048 (8.0f)

#define kHalfPi 1.5707964f  // 0x4e1b28
// FUNCTION: RALLYTROPHY 0x475c00
// Draws the picture of the sun in the direction `direction`; Update draws the rings.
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

// FUNCTION: RALLYTROPHY 0x475eb0
// Updates the sky for the camera and draws the lens flare sprites of the sun when the line of sight to it is free.
// v reused for the y half extent and (float)cos beside sinf are both needed; both are
// tagged fakematch below.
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
    Vec3 sun = direction + camera->world.translation();
    device->ProjectPoint(&clip, sun);
    if (clip.z <= 0.0f) {
        return;
    }
    Vec3 n(clip.x, clip.y, clip.w);
    n *= 1.0f / n.Length();
    device->ClipToScreen(&clip);
    int iw = device->m_width;
    float w = (float)iw;
    int ih = device->m_height;
    float h = (float)ih;
    Vec2 half(w * 0.5f, h * 0.5f);
    Vec2 corner;
    corner.x = clip.x - half.x;
    corner.y = clip.y - half.y;
    float a = fabsf(n.z);
    Vec3 q = camera->world.translation();
    Vec3 r = q + direction;
    Vec3 d = r - q;
    float sc = 150.0f / (r - q).Length();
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
        float e = l->params[SkyLayer::AlphaExponent];
        float v = (float)pow(a, e) * t * 255.0f;
        int c = FloatToInt(v);
        color.a = color.b = color.g = color.r = (BYTE)c;
        if ((BYTE)c <= 2) {
            continue;
        }
        float s = (g * l->params[SkyLayer::OffsetGain] + 1.0f) * l->params[SkyLayer::Scale] * 0.5f;
        // tx stays on the x87 stack across cos/sin, so it is a double.
        // fakematch: 2026-12-25 (iteration 361, untagged until now): a double only for the bytes; as a float 403 bytes differ.
        double tx = s * prev;
        // fakematch: 2026-12-23 (iteration 329): v holds the y half extent from here on (was `float ty = y * s;`). One variable for both values has
        // the references that put it in the original's slot [ebp+0x10], with y at +0x14 and cs at -0x14.
        v = y * s;
        Vec2 P;
        P.x = corner.x * l->params[SkyLayer::Parallax] + half.x;
        P.y = corner.y * l->params[SkyLayer::Parallax] + half.y;
        float ang = phase * l->params[SkyLayer::RotationGain];
        // fakematch: 2026-12-23 (iteration 329): (float)cos beside sinf (was cosf): one entry fewer in the scheduling window of the four quad
        // corners. cosf / sinf leaves 10 differing lines, (float)cos / (float)sin 14.
        float cs = (float)cos(ang);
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

// Behind its use, as the other constants of this kind.
extern const float kEight = 8.0f;  // 0x4e2048

// FUNCTION: RALLYTROPHY 0x476490
// SYMBOL: ??HVec2@@QBE?AV0@ABV0@@Z
// An inline member of include/vec2.h, never expanded (it returns or takes a class with a destructor by value, which VC6 does not inline under /GX):
// emitted behind the ctype guard of this unit, the first that calls it.
