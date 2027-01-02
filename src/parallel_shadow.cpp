// The car shadow renderer ParallelShadow, its software scan converter and file statics.
#include "race.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "dot_product.h"
// The place of this pragma matters for the match.
#pragma hdrstop
#include "parallel_shadow.h"
#include <math.h>
#include <string.h>
#include "x87_xform.h"
#include "x87_cross.h"
#include "scene_object.h"


#include "float_to_int.h"
#include "debug_log.h"


// fakematch: a throwaway derived class emits the vtable and the deleting destructor.
class ShadowInterfaceImpl : public StageAnimator {
public:
    virtual void Update() {}
};
StageAnimator* NewShadowInterface() { return new ShadowInterfaceImpl; }
#pragma inline_depth(0)
void ReleaseShadowInterface(StageAnimator* p) { p->StageAnimator::~StageAnimator(); }
#pragma inline_depth()

// FUNCTION: RALLYTROPHY 0x46fe80
// SYMBOL: ??1StageAnimator@@UAE@XZ

// FUNCTION: RALLYTROPHY 0x46fe90
// SYMBOL: ??_GStageAnimator@@UAEPAXI@Z

// File-scope objects.

// The statics of the shadow pass.
// The order of the definitions without initializer matters for the match.
ShadowLight g_shadowLight;            // 0x561af8
BYTE g_shadowLutR[256];               // 0x5619f8
BYTE g_shadowLutG[256];               // 0x5618f8
BYTE g_shadowLutB[256];               // 0x5617f8
BYTE g_shadowLutA[256];               // 0x5616f8: nothing uses it
WORD g_shadowRemap[0x4000];           // 0x5596f8
ProjVertex g_proj[0x4000];            // 0x5096f8
Vec3 g_shadowCentre;                  // 0x5096e8
float g_shadowRadius;                 // 0x5096e4
float g_shadowHalfWidth;              // 0x5096e0
float g_shadowHalfHeight;             // 0x5096dc
float g_shadowScaleX;                 // 0x5096d8
float g_shadowScaleY;                 // 0x5096d4
int g_shadowTriangleCount;            // 0x5096d0
int g_shadowVertexCount;              // 0x5096cc
WORD* g_shadowIndexOut;               // 0x5096c8
SceneVertex* g_shadowVertexOut;      // 0x5096c4
int g_shadowVertexBase;               // 0x5096c0
SceneTransform g_shadowView;               // 0x509680
SceneTransform g_shadowViewInverse;        // 0x509640
SceneTransform g_shadowObjectToLight;      // 0x509600
SceneTransform g_shadowCarWorld;           // 0x5095c0
SceneTransform g_shadowLightToObject;      // 0x509580
Vec3 g_shadowAxisX;                   // 0x509570
Vec3 g_shadowAxisY;                   // 0x509560
ShadowAxes g_shadowAxes;              // 0x509540
BYTE* g_scanline;                      // 0x50953c
int g_pitch;                           // 0x509538
WORD g_fillColor16;                    // 0x509534
int g_fillColor32;                     // 0x509530
FrustumPlane g_shadowPlanes[3];        // 0x509500

// FUNCTION: RALLYTROPHY 0x46feb0
// SYMBOL: _$E21

// FUNCTION: RALLYTROPHY 0x46fec0
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x46fed0
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x46fee0
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x46fef0
// SYMBOL: _$E26

// FUNCTION: RALLYTROPHY 0x46ff00
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x46ff20
// SYMBOL: _$E25

// FUNCTION: RALLYTROPHY 0x46ff30
// SYMBOL: _$E24

// FUNCTION: RALLYTROPHY 0x46ff50
// SYMBOL: _$E31

// FUNCTION: RALLYTROPHY 0x46ff60
// SYMBOL: _$E28

// FUNCTION: RALLYTROPHY 0x46ff70
// SYMBOL: _$E30

// FUNCTION: RALLYTROPHY 0x46ff80
// SYMBOL: _$E29

// FUNCTION: RALLYTROPHY 0x46ff90
// SYMBOL: _$E36

// FUNCTION: RALLYTROPHY 0x46ffa0
// SYMBOL: _$E33

// FUNCTION: RALLYTROPHY 0x46ffb0
// SYMBOL: _$E35

// FUNCTION: RALLYTROPHY 0x46ffc0
// SYMBOL: _$E34

// FUNCTION: RALLYTROPHY 0x46ffd0
// SYMBOL: _$E41

// FUNCTION: RALLYTROPHY 0x46ffe0
// SYMBOL: _$E38

// FUNCTION: RALLYTROPHY 0x46fff0
// SYMBOL: _$E40

// FUNCTION: RALLYTROPHY 0x470000
// SYMBOL: _$E39

// FUNCTION: RALLYTROPHY 0x470010
// SYMBOL: _$E46

// FUNCTION: RALLYTROPHY 0x470020
// SYMBOL: _$E43

// FUNCTION: RALLYTROPHY 0x470030
// SYMBOL: _$E45

// FUNCTION: RALLYTROPHY 0x470040
// SYMBOL: _$E44

// FUNCTION: RALLYTROPHY 0x470050
// SYMBOL: _$E51

// FUNCTION: RALLYTROPHY 0x470060
// SYMBOL: _$E48

// FUNCTION: RALLYTROPHY 0x470070
// SYMBOL: _$E50

// FUNCTION: RALLYTROPHY 0x470080
// SYMBOL: _$E49

// FUNCTION: RALLYTROPHY 0x470090
// SYMBOL: _$E56

// FUNCTION: RALLYTROPHY 0x4700a0
// SYMBOL: _$E53

// FUNCTION: RALLYTROPHY 0x4700b0
// SYMBOL: _$E55

// FUNCTION: RALLYTROPHY 0x4700c0
// SYMBOL: _$E54

// FUNCTION: RALLYTROPHY 0x4700d0
// SYMBOL: _$E61

// FUNCTION: RALLYTROPHY 0x4700e0
// SYMBOL: _$E58

// FUNCTION: RALLYTROPHY 0x4700f0
// SYMBOL: _$E60

// FUNCTION: RALLYTROPHY 0x470100
// SYMBOL: _$E59

// FUNCTION: RALLYTROPHY 0x470110
// SYMBOL: _$E66

// FUNCTION: RALLYTROPHY 0x470120
// SYMBOL: _$E63

// FUNCTION: RALLYTROPHY 0x470130
// SYMBOL: _$E65

// FUNCTION: RALLYTROPHY 0x470140
// SYMBOL: _$E64

// FUNCTION: RALLYTROPHY 0x470150
// SYMBOL: _$E71

// FUNCTION: RALLYTROPHY 0x470160
// SYMBOL: _$E68

// FUNCTION: RALLYTROPHY 0x470180
// SYMBOL: _$E70

// FUNCTION: RALLYTROPHY 0x470190
// SYMBOL: _$E69




// Builds the three 256-entry color tables (R, G, B) from the light color: each is the light falloff curve of one
// channel (dim = 0.9 * channel) sampled at i / 255, zero beyond 1 - channel. A black channel clears its table.
// Sharing `c` and the loop counter between the loops matters for the match.
// FUNCTION: RALLYTROPHY 0x4701b0
// History: analysis/history/parallel_shadow.md
void BuildColourLuts(const Vec3* light)
{
    g_shadowLight.r = light->x;
    g_shadowLight.g = light->y;
    // The original divides; a multiplication by the reciprocal doesn't match.
    g_shadowLight.average = (light->y + light->y + light->x) / 3.0f;
    g_shadowLight.b = light->z;
    Vec3 dim;
    float c;
    int i;
    dim.x = light->x * 0.9f;
    dim.y = light->y * 0.9f;
    dim.z = light->z * 0.9f;
    c = g_shadowLight.r;
    if (g_shadowLight.r == 0.0f) {
        memset(g_shadowLutR, 0, 256);
    } else {
        float limit = 1.0f - g_shadowLight.r;
        for (i = 0; i < 256; i++) {
            float f = (float)i * (1.0f / 255.0f);
            if (f > limit)
                g_shadowLutR[i] = 0;
            else
                g_shadowLutR[i] = (BYTE)FloatToInt((dim.x / (f + c) - dim.x) * 255.0f);
        }
    }
    c = g_shadowLight.g;
    if (g_shadowLight.g == 0.0f) {
        memset(g_shadowLutG, 0, 256);
    } else {
        float limit = 1.0f - g_shadowLight.g;
        for (i = 0; i < 256; i++) {
            float f = (float)i * (1.0f / 255.0f);
            if (f > limit)
                g_shadowLutG[i] = 0;
            else
                g_shadowLutG[i] = (BYTE)FloatToInt((dim.y / (f + c) - dim.y) * 255.0f);
        }
    }
    c = g_shadowLight.b;
    if (g_shadowLight.b == 0.0f) {
        memset(g_shadowLutB, 0, 256);
    } else {
        float limit = 1.0f - g_shadowLight.b;
        for (i = 0; i < 256; i++) {
            float f = (float)i * (1.0f / 255.0f);
            if (f > limit)
                g_shadowLutB[i] = 0;
            else
                g_shadowLutB[i] = (BYTE)FloatToInt((dim.z / (f + c) - dim.z) * 255.0f);
        }
    }
}

// Reading the arrays through this->mesh and the single vertex pointer matter for the match.
// FUNCTION: RALLYTROPHY 0x4703c0
// History: analysis/history/parallel_shadow.md
ParallelShadow::ParallelShadow()
{
    sysTexture = 0;
    SetBaked(1);
    ownBounds.flags &= 0xfc;
    flags |= 1;
    ready = 0;
    MeshChunk* m = new MeshChunk;
    mesh = m;
    m->material = &shadowMaterial;
    mesh->vertices = new SceneVertex[0x400];
    mesh->indices = new WORD[0xc00];
    SceneVertex* v = mesh->vertices;
    for (int k = 0; k < 0x400; k++) {
        v[k].color = (DWORD)-1;
        v[k].u2 = 0.0f;
        mesh->vertices[k].v2 = 0.0f;
        v = mesh->vertices;
        v[k].normal.x = 0.0f;
        v[k].normal.y = 0.0f;
        v[k].normal.z = 0.0f;
    }
    for (int i = 0; i < 4; ++i)
        casters[i] = 0;
    lightMask = 1;
}

// FUNCTION: RALLYTROPHY 0x470540
// SYMBOL: ??_GParallelShadow@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x470560
ParallelShadow::~ParallelShadow()
{
    delete mesh;
    delete sysTexture;
    delete shadowMaterial.texture;
}

// Allocates the shadow texture: a render target if the device can draw into textures, else a texture that the software
// rasterizer fills through a system memory copy.
// The order of the material settings matters for the match.
// FUNCTION: RALLYTROPHY 0x470610
// History: analysis/history/parallel_shadow.md
void ParallelShadow::Create(RenderDevice* device, int size)
{
    VidDevice* textures = device->textures;
    Texture* tex = new Texture("ParallelShadow");
    shadowMaterial.texture = tex;
    int w = size;
    int h = size;
    if (g_renderOptions.renderToTexture) {
        shadowMaterial.srcBlend = 1;
        shadowMaterial.alphaOp = 1;
        Sprite::SetColor(shadowMaterial.diffuse.v, 0, 0, 0, 1.0f);
        Sprite::SetColor(shadowMaterial.emissive.v, 0, 0, 0, 0);
        Sprite::SetColor(shadowMaterial.ambient.v, 0, 0, 0, 0);
        shadowMaterial.destBlend = 3;
        shadowMaterial.colorOp = 7;
        shadowMaterial.flags = 0xe;
        shadowMaterial.zBias = 8;
        shadowMaterial.materialSources = 0xb;
        Sprite::SetColor(shadowMaterial.specular.v, 0, 0, 0, 0);
        shadowMaterial.fogColorMode = 2;
        shadowMaterial.effect = 0;
        if (textures->MakeRenderTarget(tex, w, h, 0)) {
            ready = 1;
        }
    } else {
        shadowMaterial.srcBlend = 1;
        shadowMaterial.alphaOp = 1;
        Sprite::SetColor(shadowMaterial.diffuse.v, 0, 0, 0, 1.0f);
        Sprite::SetColor(shadowMaterial.emissive.v, 0, 0, 0, 0);
        Sprite::SetColor(shadowMaterial.ambient.v, 0, 0, 0, 0);
        shadowMaterial.destBlend = 3;
        shadowMaterial.colorOp = 7;
        shadowMaterial.flags = 0xe;
        shadowMaterial.zBias = 8;
        shadowMaterial.materialSources = 0xb;
        Sprite::SetColor(shadowMaterial.specular.v, 0, 0, 0, 0);
        shadowMaterial.fogColorMode = 2;
        shadowMaterial.effect = 0;
        int fmt = textures->PickFormat(2, 2);
        textures->FitSize(&w, &h, 0);
        format = fmt;
        sysTexture = new Texture("sys");
        sysTexture = textures->MakeSurface(sysTexture, fmt, w, h, 7);
        if (fmt == 4 || fmt == 7) {
            is32bit = 1;
        } else {
            is32bit = 0;
        }
        if (textures->MakeTexture(tex, fmt, w, h, 0x17)) {
            ready = 1;
        }
    }
}


// FUNCTION: RALLYTROPHY 0x4708e0
void ParallelShadow::Render(RenderDevice* device, Camera* camera)
{
    if (!(flags & 3) && ready) {
        device->SetMaterial(mesh->material);
        mesh->lightState = 0;
        mesh->transformOwner = 0;
        device->ResetWorldMatrix(1);
        device->DrawBufferedMesh(mesh);
    }
}

struct Quad4 { float a, b, c, d; };

// SetInverseOf is inline in include/parallel_shadow.h.
// FUNCTION: RALLYTROPHY 0x472c90
// SYMBOL: ?SetInverseOf@SceneTransform@@QAEXABU1@@Z
// History: analysis/history/parallel_shadow.md

// Dot product summed from the z term down.
static inline float DotFromZ(const Vec3& a, const Vec3& b)
{
    float d = a.z * b.z;
    d += a.y * b.y;
    d += a.x * b.x;
    return d;
}
// The inverse of a rigid transform: the transposed rotation, and minus the translation dotted with each row.
static inline void SetInverse(SceneTransform& out, const SceneTransform& m)
{
    out.SetInverseOf(m);
    out.m[12] = -DotZYX(m.Row(0), m.Row(3));
    out.m[13] = -DotZYX(m.Row(1), m.Row(3));
    out.m[14] = -DotZYX(m.Row(2), m.Row(3));
}
// Sets the last column (0, 0, 0, 1) of a rigid transform.
static inline void SetAffineColumn(SceneTransform& out)
{
    out.m[3] = out.m[7] = out.m[11] = 0.0f;
    out.m[15] = 1.0f;
}
// Sets up the shadow volume of a caster for this frame: the three box sides that face the light, the light space
// matrices and extents, and the side planes. Then collects the triangles that receive the shadow (ProjectMeshes) and,
// if there are any, draws the shadow texture; else the shadow stays hidden.
// fakematch: 2026-12-23: which values have names is a computed set; they decide the operand order.
// FUNCTION: RALLYTROPHY 0x470940
// History: analysis/history/parallel_shadow.md
void ParallelShadow::Prepare(RenderDevice* device, void* unused, DrawContext* context, ModelObject* lead, int unused2)
{
    flags |= 1;
    if (ready) {
        g_shadowVertexOut = mesh->vertices;
        g_shadowIndexOut = mesh->indices;
        g_shadowVertexBase = 0;
        g_shadowVertexCount = 0;
        g_shadowTriangleCount = 0;
        Vec3 c;
        // The order of these products matters for the match.
        if (DotFromZ(lead->world.Row(2), LightRow(2)) <= 0.0f) {
            g_shadowPlanes[0].normal = lead->world.Row(2);
            c = lead->position;
            c += lead->world.Row(2) * (lead->ownBounds.max.z + 0.01f);
        } else {
            g_shadowPlanes[0].normal = -lead->world.Row(2);
            c = lead->position;
            c += lead->world.Row(2) * (lead->ownBounds.min.z - 0.01f);
        }
        // DotXZY keeps the association of the original; a plain sum rounds differently.
        g_shadowPlanes[0].d = DotXZY(g_shadowPlanes[0].normal, c);

        if (DotFromZ(lead->world.Row(1), LightRow(2)) <= 0.0f) {
            g_shadowPlanes[1].normal = lead->world.Row(1);
            c = lead->position;
            c += lead->world.Row(1) * (lead->ownBounds.max.y + 0.01f);
        } else {
            g_shadowPlanes[1].normal = -lead->world.Row(1);
            c = lead->position;
            c += lead->world.Row(1) * (lead->ownBounds.min.y - 0.01f);
        }
        g_shadowPlanes[1].d = DotFromZ(g_shadowPlanes[1].normal, c);

        // fakematch: 2026-12-24: only this row has a name; the two above are read directly.
        const Vec3& right = lead->world.Row(0);
        if (DotFromZ(right, LightRow(2)) <= 0.0f) {
            g_shadowPlanes[2].normal = right;
            c = lead->position;
            c += right * (lead->ownBounds.max.x + 0.01f);
        } else {
            g_shadowPlanes[2].normal = -right;
            c = lead->position;
            c += right * (lead->ownBounds.min.x - 0.01f);
        }
        g_shadowPlanes[2].d = DotFromZ(g_shadowPlanes[2].normal, c);
        Vec3 lo = lead->ownBounds.min;
        Vec3 hi = lead->ownBounds.max;

        float low = 1000.0f;
        for (int i = 0; i < 4; i++) {
            if (casters[i] && casters[i]->position.y < low)
                low = casters[i]->position.y;
        }
        low -= 0.35f;
        if (low < lo.y)
            lo.y = low;
        lo.x -= 0.1f;
        hi.x += 0.1f;
        Vec3 half;
        half = lo + hi;
        half.x *= 0.5f;
        half.y *= 0.5f;
        half.z *= 0.5f;
        X87Xform(&g_shadowCentre.x, &half.x, lead->world.m);
        g_shadowCarWorld = lead->world;
        g_shadowView.right = LightRow(0);
        g_shadowView.up = LightRow(1);
        g_shadowView.forward = LightRow(2);
        g_shadowView.position = g_shadowCentre;
        // The chained zero stores and the association of the translation sums matter for the match.
        SetAffineColumn(g_shadowView);
        SetInverse(g_shadowViewInverse, g_shadowView);
        g_shadowObjectToLight.Multiply(&lead->world, &g_shadowViewInverse);

        Vec3 corners[8];
        corners[0].x = corners[1].x = corners[4].x = corners[5].x = lo.x;
        corners[2].x = corners[3].x = corners[6].x = corners[7].x = hi.x;
        corners[0].y = corners[1].y = corners[2].y = corners[3].y = lo.y;
        corners[4].y = corners[5].y = corners[6].y = corners[7].y = hi.y;
        corners[0].z = corners[3].z = corners[4].z = corners[7].z = lo.z;
        corners[1].z = corners[2].z = corners[5].z = corners[6].z = hi.z;
        float maxX = 0.0f;
        float maxY = 0.0f;
        for (int j = 0; j < 8; j++) {
            Vec3 t;
            X87Xform(&t.x, &corners[j].x, g_shadowObjectToLight.m);
            if (fabs(t.x) > maxX)
                maxX = (float)fabs(t.x);
            if (fabs(t.y) > maxY)
                maxY = (float)fabs(t.y);
        }
        g_shadowHalfWidth = maxX * 1.01f;
        g_shadowRadius = lead->ownBounds.radius;
        g_shadowAxisX = LightRow(0);
        g_shadowHalfHeight = maxY * 1.01f;
        g_shadowScaleX = 0.5f / g_shadowHalfWidth;
        g_shadowScaleY = 0.5f / g_shadowHalfHeight;
        g_shadowAxisY = -LightRow(1);
        g_shadowAxes.u = g_shadowAxisX * g_shadowScaleX;
        g_shadowAxes.v = g_shadowAxisY * g_shadowScaleY;

        for (int v = 0; v < context->roots.m_count; v++) {
            ModelObject* o = (ModelObject*)context->roots.m_data[v];
            if (o->IsCurrent() && o->type == 1 && (o->flags & 4) && o->triangleCache != 0) {
                // fakematch: 2026-12-25: a second name for g_shadowCentre; without it 8 bytes differ, with `d -= ...`
                // 35 bytes more.
                // History: analysis/history/parallel_shadow.md
                const Vec3& centre = g_shadowCentre;
                Vec3 d; d.x = centre.x - o->ownBounds.center.x; d.y = centre.y - o->ownBounds.center.y; d.z = centre.z - o->ownBounds.center.z;
                float r = g_shadowRadius + o->ownBounds.radius;
                float dist = d.Dot(LightRow(2));
                if (dist >= -r) {
                    d -= dist * LightRow(2);
                    if (d.SquaredLength() <= r * r)
                        ProjectMeshes(o);
                }
            }
        }
        // The early return matters for the match.
        DEBUG_LOG("numpolys: %i", g_shadowTriangleCount);
        if (g_shadowTriangleCount == 0)
            return;
        flags &= 0xfe;
        mesh->vertexCount = g_shadowVertexCount;
        mesh->triangleCount = g_shadowTriangleCount;
        g_shadowView.right = g_shadowAxisX;
        g_shadowView.up = -g_shadowAxisY;
        X87Cross(&g_shadowView.forward.x, &g_shadowView.right.x, &g_shadowView.up.x);
        // Writing the matrices row by row and the association (x + z) + y matter for the match.
        SetAffineColumn(g_shadowView);
        g_shadowView.position = g_shadowCentre;
        SetInverse(g_shadowViewInverse, g_shadowView);
        *(Quad4*)casterMaterial.emissive.v = *(Quad4*)&g_shadowLight;
        casterMaterial.emissive.v[0] *= 0.9f;
        casterMaterial.diffuse.v[0] = 0.0f;
        casterMaterial.diffuse.v[1] = 0.0f;
        casterMaterial.diffuse.v[2] = 0.0f;
        casterMaterial.diffuse.v[3] = 0.0f;
        casterMaterial.emissive.v[1] *= 0.9f;
        casterMaterial.materialSources = 0xf;
        casterMaterial.flags = 2;
        casterMaterial.ambient.v[0] = 0.0f;
        casterMaterial.ambient.v[1] = 0.0f;
        casterMaterial.ambient.v[2] = 0.0f;
        casterMaterial.ambient.v[3] = 0.0f;
        casterMaterial.colorOp = 3;
        casterMaterial.emissive.v[2] *= 0.9f;
        casterMaterial.alphaOp = 1;
        casterMaterial.emissive.v[3] *= 0.9f;
        if (g_renderOptions.renderToTexture)
            RenderToTexture(lead);
        else
            RasteriseSoftware(lead);
    }
}

// Software back end: fills the system texture, rasterizes the lead object and the four casters, and uploads it.
// FUNCTION: RALLYTROPHY 0x471650
void ParallelShadow::RasteriseSoftware(ModelObject* lead)
{
    if (!sysTexture || !ready) {
        return;
    }
    VidImage* s = sysTexture->Lock();
    surface = s;
    if (!s) {
        return;
    }
    memset(s->data, 0xff, s->pitch * s->height);
    unsigned r = FloatToInt(casterMaterial.emissive.v[0] * 255.0f);
    unsigned g = FloatToInt(casterMaterial.emissive.v[1] * 255.0f);
    unsigned b = FloatToInt(casterMaterial.emissive.v[2] * 255.0f);
    if (is32bit) {
        g_fillColor32 = ((r << 8) | g) << 8 | b;
    } else {
        switch (format) {
        case 1:
        case 5: {
            WORD v = r >> 3;
            v <<= 5;
            v |= g >> 3;
            v <<= 5;
            v |= b >> 3;
            g_fillColor16 = v;
            break;
        }
        case 2: {
            WORD v = r >> 3;
            v <<= 6;
            v |= g >> 2;
            v <<= 5;
            v |= b >> 3;
            g_fillColor16 = v;
            break;
        }
        case 6: {
            WORD v = r >> 4;
            v <<= 4;
            v |= g >> 4;
            v <<= 4;
            v |= b >> 4;
            g_fillColor16 = v;
            break;
        }
        }
    }
    RasteriseObject(lead);
    for (int i = 0; i < 4; i++) {
        if (casters[i]) {
            RasteriseObject(casters[i]);
        }
    }
    sysTexture->Unlock();
    shadowMaterial.texture->CopyFrom(sysTexture, 0, 0);
}

// Hardware back end: renders the casters orthographically into the render target texture.
// FUNCTION: RALLYTROPHY 0x4717e0
void ParallelShadow::RenderToTexture(ModelObject* lead)
{
    Texture* target = shadowMaterial.texture;
    int width = target->width;
    int height = target->height;
    if (!width || !height) {
        return;
    }
    int vx, vy, vw, vh;
    g_renderDevice->GetViewport(&vx, &vy, &vw, &vh);
    SceneTransform proj;
    memset(&proj, 0, sizeof(proj));
    proj.m[0] = 1.0f / g_shadowHalfWidth;
    proj.m[5] = 1.0f / g_shadowHalfHeight;
    proj.m[10] = 1.0f / 99.0f;
    proj.m[14] = -1.0f / 99.0f;
    proj.m[15] = 1.0f;
    g_shadowView.Row(3) -= 10.0f * g_shadowView.Row(2);
    g_renderDevice->SetRenderState(1, 2);
    g_renderDevice->DisableLights();
    g_renderDevice->EnableLights(0);
    g_renderDevice->PushRenderTarget();
    g_renderDevice->SetRenderTarget(shadowMaterial.texture, 0, 0, 0);
    ColorF white(1.0f, 1.0f, 1.0f, 1.0f);
    g_renderDevice->SetClearColor(white);
    if (g_renderDevice->BeginScene()) {
        g_renderDevice->SetRenderState(5, 0);
        g_renderDevice->SetDepthFunc(8);
        g_renderDevice->Clear(1);
        g_renderDevice->SetWorldMatrix(g_shadowCarWorld.m, 0);
        g_renderDevice->SetCameraMatrix(g_shadowView.m, 0);
        g_renderDevice->SetOrtho(proj.m, 1.0f, 1.0f, 100.0f, 1);
        g_renderDevice->SetMaterial(&casterMaterial);
        DrawCaster(lead);
        for (int i = 0; i < 4; i++) {
            if (casters[i]) {
                DrawCaster(casters[i]);
            }
        }
        g_renderDevice->EndScene();
    }
    g_renderDevice->PopRenderTarget();
    g_renderDevice->SetViewport(vx, vy, vw, vh);
    g_renderDevice->SetRenderState(5, 1);
    g_renderDevice->SetDepthFunc(4);
}


// fakematch: 2026-12-25: __forceinline; as plain inline, 1176 bytes of ProjectMeshes differ.
__forceinline WORD EmitVertex(WORD vi, SceneVertex* src)
{
    WORD n = g_shadowRemap[vi];
    if (n == 0xffff) {
        WORD index = g_shadowRemap[vi] = (WORD)g_shadowVertexBase;
        g_shadowVertexOut->position.x = src->position.x;
        g_shadowVertexOut->position.y = src->position.y;
        g_shadowVertexOut->position.z = src->position.z;
        g_shadowVertexOut->position += src->normal * 0.005f;
        Vec3 dd(src->position);
        dd -= g_shadowCentre;
        g_shadowVertexOut->red = g_shadowLutR[src->red];
        g_shadowVertexOut->green = g_shadowLutG[src->green];
        g_shadowVertexOut->blue = g_shadowLutB[src->blue];
        g_shadowVertexOut->alpha = 0;
        g_shadowVertexOut->u = dd.x * g_shadowAxes.u.x + dd.y * g_shadowAxes.u.y + dd.z * g_shadowAxes.u.z + 0.5f;
        g_shadowVertexOut->v = dd.x * g_shadowAxes.v.x + dd.y * g_shadowAxes.v.y + dd.z * g_shadowAxes.v.z + 0.5f;
        g_shadowVertexCount++;
        g_shadowVertexOut++;
        g_shadowVertexBase++;
        n = index;
    }
    return n;
}

// Returns the signed distance of a point from a plane of the shadow volume.
static inline float PlaneDistance(const FrustumPlane& plane, const Vec3& p)
{
    return p.x * plane.normal.x + p.y * plane.normal.y + p.z * plane.normal.z - plane.d;
}

// Lays the shadow over a piece of scenery that receives it: collects the triangles of `obj` that face the light and are
// not completely outside one of the three planes of the shadow volume, with their colors and texture coordinates. Only
// meshes with destBlend 1 are used.
// The declaration order, DotFromZ and the reference to the shadow center matter for the match.
// FUNCTION: RALLYTROPHY 0x471ab0
// History: analysis/history/parallel_shadow.md
void ParallelShadow::ProjectMeshes(ModelObject* obj)
{
    unsigned i = 0;
    obj->meshes.At(i);
    MeshTriangleCache* table = obj->triangleCache;
    MeshNode* node = obj->meshes.At(i);
    unsigned count = node->chunks.size();
    for (i = 0; i < count; i++) {
        MeshChunk* mesh = node->chunks[i];
        if (mesh->material->destBlend != 1) {
            continue;
        }
        TriangleRecord* f = table->records[i];
        unsigned nv = mesh->vertexCount;
        unsigned nf = mesh->triangleCount;
        if (nv > 0x4000) {
            continue;
        }
        memset(g_shadowRemap, 0xff, nv * 2);
        WORD* idx = mesh->indices;
        SceneVertex* verts = mesh->vertices;
        // One record pointer stepped with j matters for the match.
        for (unsigned j = 0; j < nf; j++, f++, idx += 3) {
            // Naming the light row once per face matters for the match.
            // History: analysis/history/parallel_shadow.md
            const TriangleRecord& face = *f;
            const Vec3& light = LightRow(2);
            float dn = DotFromZ(face.normal, light);
            if (!(*(unsigned*)&dn & 0x80000000)) {
                continue;
            }
            float faceRadius = face.circle.radius;
            const Vec3& center = face.circle.center;
            // fakematch: 2026-12-25: a second name for g_shadowCentre; without it 16 bytes differ.
            const Vec3& origin = g_shadowCentre;
            Vec3 o;
            o.x = origin.x - center.x;
            o.y = origin.y - center.y;
            o.z = origin.z - center.z;
            float s = g_shadowRadius + faceRadius;
            float d = DotFromZ(o, light);
            if (d > s) {
                continue;
            }
            o -= d * light;
            if ((o.z * o.z + o.y * o.y) + o.x * o.x > s * s) {
                continue;
            }
            bool outside = false;
            SceneVertex* v0 = verts + idx[0];
            SceneVertex* v1 = verts + idx[1];
            SceneVertex* v2 = verts + idx[2];
            for (int k = 0; k < 3; k++) {
                if ((v0->position.x * g_shadowPlanes[k].normal.x + v0->position.y * g_shadowPlanes[k].normal.y) + v0->position.z * g_shadowPlanes[k].normal.z - g_shadowPlanes[k].d > 0.0f
                    && PlaneDistance(g_shadowPlanes[k], v1->position) > 0.0f
                    && PlaneDistance(g_shadowPlanes[k], v2->position) > 0.0f) {
                    outside = true;
                    break;
                }
            }
            if (outside) {
                continue;
            }
            WORD n0 = EmitVertex(idx[0], v0);
            WORD n1 = EmitVertex(idx[1], v1);
            WORD n2 = EmitVertex(idx[2], v2);
            *g_shadowIndexOut++ = n0;
            *g_shadowIndexOut++ = n1;
            *g_shadowIndexOut++ = n2;
            g_shadowTriangleCount++;
        }
    }
}

// State of the scan converter.
static ProjVertex** s_tri;             // 0x5094fc
static int s_idxB;                     // 0x5094f8
static int s_idxA;                     // 0x5094f4: vertex edge A starts at
static int s_xA;                       // 0x5094f0
static int s_stepA;                    // 0x5094ec
static int s_rowsA;                    // 0x5094e8
static int s_xB;                       // 0x5094e4: current x of edge B
static int s_stepB;                    // 0x5094e0: x step per row of edge B (16.16)
static int s_rowsB;                    // 0x5094dc: rows left on edge B
ProjVertex* g_tri[3];                  // 0x5094d0

static const float kInvFixed = 1.0f / 65536.0f; // 0x4e1fc0

#define kFixedOne 65536.0f // 0x4e1ff4
#define kTwo 2.0f          // 0x4e1b44

// Projects the triangles of a caster's meshes that face the light into the shadow plane (16.16 fixed point) and fills
// them into the locked shadow surface.
// The inline dot products and the directly named matrix entries matter for the match.
// FUNCTION: RALLYTROPHY 0x4721b0
// History: analysis/history/parallel_shadow.md
void ParallelShadow::RasteriseObject(ModelObject* obj)
{
    g_shadowObjectToLight.Multiply(&obj->world, &g_shadowViewInverse);
    // The translation is row 3 of g_shadowLightToObject, so SetInverse writes it.
    SetInverse(g_shadowLightToObject, g_shadowObjectToLight);
    VidImage* surf = surface;
    int half = surf->width >> 1;
    // The inner parentheses matter for the match.
    float h = (float)half;
    float t = (float)half - kTwo;
    float a = t / g_shadowHalfWidth;
    float b = t / g_shadowHalfHeight;
    g_shadowObjectToLight.m[0] *= a;
    g_shadowObjectToLight.m[4] *= a;
    g_shadowObjectToLight.m[8] *= a;
    g_shadowObjectToLight.m[12] *= a;
    g_shadowObjectToLight.m[1] *= b;
    g_shadowObjectToLight.m[5] *= b;
    g_shadowObjectToLight.m[9] *= b;
    g_shadowObjectToLight.m[13] = -(b * g_shadowObjectToLight.m[13]);
    g_shadowObjectToLight.m[12] += h;
    g_shadowObjectToLight.m[13] += h;
    float* m = g_shadowObjectToLight.m;
    MeshNode* node = obj->meshes.At(0);
    g_scanline = surf->data;
    g_pitch = surf->pitch;
    for (unsigned i = 0; i < node->chunks.size(); i++) {
        MeshChunk* mesh = node->chunks[i];
        SceneVertex* verts = mesh->vertices;
        for (int k = 0; k < mesh->vertexCount; k++) {
            g_proj[k].visited = 0;
        }
        WORD* idx = mesh->indices;
        for (int tri = 0; tri < mesh->triangleCount; tri++, idx += 3) {
            Vec3 cross;
            const Vec3* v0 = &verts[idx[0]].position;
            const Vec3* v1 = &verts[idx[1]].position;
            const Vec3* v2 = &verts[idx[2]].position;
            // The names of edge1 / edge2 and edgeA / edgeB matter for the match.
            // History: analysis/history/parallel_shadow.md
            Vec3 edge1 = *v1;
            edge1 -= *v0;
            Vec3 edge2 = *v2;
            edge2.x -= v0->x;
            edge2.y -= v0->y;
            edge2.z -= v0->z;
            X87Cross(&cross.x, &edge1.x, &edge2.x);
            float ly = g_shadowLightToObject.forward.y, lz = g_shadowLightToObject.forward.z; float d = cross.x * g_shadowLightToObject.forward.x + lz * cross.z + ly * cross.y;
            if (*(int*)&d > 0) {
                continue;
            }
            ProjVertex* p0 = &g_proj[idx[0]];
            if (p0->visited == 0) {
                p0->visited = 1;
                float qa = m[0] * v0->x; qa = m[4] * v0->y + qa; qa = m[8] * v0->z + qa; float x = qa + m[12];
                p0->x = x;
                p0->fx = FloatToInt(x * kFixedOne);
                float qb = m[1] * v0->x; qb = m[5] * v0->y + qb; qb = m[9] * v0->z + qb; float y = m[13] - qb;
                p0->y = y;
                p0->fy = FloatToInt(y * kFixedOne);
            }
            g_tri[0] = p0;
            ProjVertex* p1 = &g_proj[idx[1]];
            if (p1->visited == 0) {
                p1->visited = 1;
                float qc = m[8] * v1->z; qc = m[4] * v1->y + qc; qc = m[0] * v1->x + qc; float x = qc + m[12];
                p1->x = x;
                p1->fx = FloatToInt(x * kFixedOne);
                float qd = m[9] * v1->z; qd = m[5] * v1->y + qd; qd = m[1] * v1->x + qd; float y = m[13] - qd;
                p1->y = y;
                p1->fy = FloatToInt(y * kFixedOne);
            }
            g_tri[1] = p1;
            ProjVertex* p2 = &g_proj[idx[2]];
            if (p2->visited == 0) {
                p2->visited = 1;
                float qe = m[4] * v2->y; qe = m[0] * v2->x + qe; qe = m[8] * v2->z + qe; float x = qe + m[12];
                p2->x = x;
                p2->fx = FloatToInt(x * kFixedOne);
                float qf = m[5] * v2->y; qf = m[1] * v2->x + qf; qf = m[9] * v2->z + qf; float y = m[13] - qf;
                p2->y = y;
                p2->fy = FloatToInt(y * kFixedOne);
            }
            g_tri[2] = p2;
            if (is32bit) {
                FillTriangle32(g_tri);
            } else {
                FillTriangle16(g_tri);
            }
        }
    }
}

// Fills a triangle with the 16-bit color: scans the two edges row by row (16.16 fixed point).
// FUNCTION: RALLYTROPHY 0x472710
void FillTriangle16(ProjVertex** tri)
{
    int top = 0;
    int bot = 0;
    int minY = tri[0]->yBits();
    int y1 = tri[1]->yBits();
    s_tri = tri;
    int maxY = tri[0]->yBits();
    if (y1 < minY) {
        minY = y1;
        top = 1;
    } else if (y1 > maxY) {
        maxY = y1;
        bot = 1;
    }
    int y2 = tri[2]->yBits();
    if (y2 < minY) {
        top = 2;
    } else if (y2 > maxY) {
        bot = 2;
    }
    s_idxA = s_idxB = top;
    while (s_idxA != bot) {
        StepEdgeA();
        if (s_rowsA > 0) {
            while (s_idxB != bot) {
                StepEdgeB();
                if (s_rowsB > 0) {
                    WORD* row = (WORD*)(g_scanline + ((tri[top]->fy + 0xffff) >> 16) * g_pitch);
                    s_xA += 0xffff;
                    s_xB += 0xffff;
                    for (;;) {
                        for (;;) {
                            int xa = s_xA;
                            int right = xa >> 16;
                            int left = s_xB >> 16;
                            for (int x = left; x < right; x++) {
                                row[x] = g_fillColor16;
                            }
                            row = (WORD*)((BYTE*)row + g_pitch);
                            if (--s_rowsA <= 0) {
                                while (s_idxA != bot) {
                                    StepEdgeA();
                                    if (s_rowsA > 0) {
                                        s_xA += 0xffff;
                                        goto doneA;
                                    }
                                }
                                return;
                            } else {
                                s_xA = xa + s_stepA;
                            }
                        doneA:
                            if (--s_rowsB <= 0) {
                                for (;;) {
                                    if (s_idxB == bot) {
                                        return;
                                    }
                                    StepEdgeB();
                                    if (s_rowsB > 0) {
                                        break;
                                    }
                                }
                                s_xB += 0xffff;
                                continue;
                            }
                            s_xB += s_stepB;
                        }
                    }
                }
            }
            return;
        }
    }
}

// Advances edge A to the next vertex (index + 1, wrapping) and sets its row count, x step and start x.
// FUNCTION: RALLYTROPHY 0x4728b0
void StepEdgeA()
{
    ProjVertex* a = s_tri[s_idxA];
    s_idxA++;
    if (s_idxA > 2) {
        s_idxA = 0;
    }
    ProjVertex* b = s_tri[s_idxA];
    int ay = a->fy;
    int by = b->fy;
    s_rowsA = ((by + 0xffff) >> 16) - ((ay + 0xffff) >> 16);
    if (s_rowsA > 0) {
        s_stepA = (int)((float)(b->fx - a->fx) / ((float)(by - ay) * kInvFixed));
        unsigned frac = ((ay + 0xffff) & 0xffff0000) - ay;
        float f = (float)frac * kInvFixed;
        s_xA = a->fx + FloatToInt(f * s_stepA);
    }
}

// Like StepEdgeA for edge B, walking backwards.
// FUNCTION: RALLYTROPHY 0x472970
void StepEdgeB()
{
    ProjVertex* a = s_tri[s_idxB];
    s_idxB--;
    if (s_idxB < 0) {
        s_idxB = 2;
    }
    ProjVertex* b = s_tri[s_idxB];
    int ay = a->fy;
    int by = b->fy;
    s_rowsB = ((by + 0xffff) >> 16) - ((ay + 0xffff) >> 16);
    if (s_rowsB > 0) {
        s_stepB = (int)((float)(b->fx - a->fx) / ((float)(by - ay) * kInvFixed));
        unsigned frac = ((ay + 0xffff) & 0xffff0000) - ay;
        float f = (float)frac * kInvFixed;
        s_xB = a->fx + FloatToInt(f * s_stepB);
    }
}

// Like FillTriangle16 for a 32-bit surface.
// FUNCTION: RALLYTROPHY 0x472a30
void FillTriangle32(ProjVertex** tri)
{
    int top = 0;
    int bot = 0;
    int minY = tri[0]->yBits();
    int y1 = tri[1]->yBits();
    s_tri = tri;
    int maxY = tri[0]->yBits();
    if (y1 < minY) {
        minY = y1;
        top = 1;
    } else if (y1 > maxY) {
        maxY = y1;
        bot = 1;
    }
    int y2 = tri[2]->yBits();
    if (y2 < minY) {
        top = 2;
    } else if (y2 > maxY) {
        bot = 2;
    }
    s_idxA = s_idxB = top;
    while (s_idxA != bot) {
        StepEdgeA();
        if (s_rowsA > 0) {
            while (s_idxB != bot) {
                StepEdgeB();
                if (s_rowsB > 0) {
                    int* row = (int*)(g_scanline + ((tri[top]->fy + 0xffff) >> 16) * g_pitch);
                    s_xA += 0xffff;
                    s_xB += 0xffff;
                    for (;;) {
                        for (;;) {
                            int xa = s_xA;
                            int right = xa >> 16;
                            int left = s_xB >> 16;
                            for (int x = left; x < right; x++) {
                                row[x] = g_fillColor32;
                            }
                            row = (int*)((BYTE*)row + g_pitch);
                            if (--s_rowsA <= 0) {
                                while (s_idxA != bot) {
                                    StepEdgeA();
                                    if (s_rowsA > 0) {
                                        s_xA += 0xffff;
                                        goto doneA;
                                    }
                                }
                                return;
                            } else {
                                s_xA = xa + s_stepA;
                            }
                        doneA:
                            if (--s_rowsB <= 0) {
                                for (;;) {
                                    if (s_idxB == bot) {
                                        return;
                                    }
                                    StepEdgeB();
                                    if (s_rowsB > 0) {
                                        break;
                                    }
                                }
                                s_xB += 0xffff;
                                continue;
                            }
                            s_xB += s_stepB;
                        }
                    }
                }
            }
            return;
        }
    }
}

// Draws every mesh of a caster with the shadow material, in its world matrix.
// FUNCTION: RALLYTROPHY 0x472bb0
void ParallelShadow::DrawCaster(ModelObject* caster)
{
    g_renderDevice->SetWorldMatrix(caster->world.m, 1);
    MeshNode* node = caster->meshes.At(0);
    for (unsigned i = 0; i < node->chunks.size(); i++) {
        MeshChunk* m = node->chunks[i];
        int saved = m->lightState;
        m->lightState = 0;
        g_renderDevice->DrawBufferedMesh((MeshChunk*)m);
        m->lightState = saved;
    }
}

// FUNCTION: RALLYTROPHY 0x472c20
void ParallelShadow::SetLightMatrix(const float* m)
{
    memcpy(lightMatrix.m, m, 0x40);
}

// FUNCTION: RALLYTROPHY 0x472c40
void ParallelShadow::SetCaster(ModelObject* caster, int index)
{
    casters[index] = caster;
}


// FUNCTION: RALLYTROPHY 0x472c60
// SYMBOL: _$E78

// FUNCTION: RALLYTROPHY 0x472c80
// SYMBOL: _$E77
