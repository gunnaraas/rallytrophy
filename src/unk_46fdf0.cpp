// ParallelShadow (0x46fdf0-0x472c8f): the car shadow renderer, its software scan converter and the
// file statics. Map: analysis/range-46fdf0.md.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_47b4c0.h"
#include "unk_474c50.h"
#include "unk_46fdf0.h"
#include <math.h>
#include <string.h>
#include "x87_xform.h"
#include "x87_cross.h"
#include "scene_object.h"


// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"


// FUNCTION: RALLYTROPHY 0x46fdf0
// SYMBOL: ??GVec2@@QBE?AV0@ABV0@@Z
// (match.py's definition matcher cannot read an operator name; the line below stands in for it)
void Vec2OperatorPlaceholder();
Vec2 Vec2::operator-(const Vec2& o) const
{
    return Vec2(x - o.x, y - o.y);
}

// FUNCTION: RALLYTROPHY 0x46fe20
// SYMBOL: ??DVec2@@QBE?AV0@M@Z
// (match.py's definition matcher cannot read an operator name; the line below stands in for it)
void Vec2OperatorPlaceholder();
Vec2 Vec2::operator*(float s) const
{
    return Vec2(s * x, s * y);
}

// FUNCTION: RALLYTROPHY 0x46fe50
// SYMBOL: ??KVec2@@QBE?AV0@M@Z
// (match.py's definition matcher cannot read an operator name; the line below stands in for it)
void Vec2OperatorPlaceholder();
Vec2 Vec2::operator/(float s) const
{
    float t = 1.0f / s;
    return Vec2(t * x, t * y);
}

// 2026-12-14 (iteration 189): ShadowInterface is StageAnimator (stage_animator.h); the names below keep the old spelling.
// The abstract base's out-of-line destructor (0x46fe80, no callers) and scalar deleting destructor (0x46fe90).
// fakematch: the classes deriving from ShadowInterface are not in this module's code, so a throwaway derived class
// emits the vtable and the deleting destructor, and a call with inlining off keeps the destructor out of line.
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
typedef void Generated_46fe80();

// FUNCTION: RALLYTROPHY 0x46fe90
// SYMBOL: ??_GStageAnimator@@UAEPAXI@Z
typedef void Generated_46fe90();

// File-scope objects (original: 11 static initialiser groups at 0x46feb0-0x4701af; each group is a
// wrapper, the initialiser, the atexit registration and the destructor thunk).

// 2026-12-24 (iteration 340): the shadow pass's statics under their own names, in the order of the initialisers, which is also the order of their
// addresses from high to low (previous lines, with stand-ins s_mat0..4 and s_empty1..10: commit aa0cbe30).
ShadowLight g_shadowLight;            // 0x561af8
BYTE g_shadowLutR[256];               // 0x5619f8
BYTE g_shadowLutG[256];               // 0x5618f8
BYTE g_shadowLutB[256];               // 0x5617f8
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
ShadowMat g_shadowView;               // 0x509680
ShadowMat g_shadowViewInverse;        // 0x509640
ShadowMat g_shadowObjectToLight;      // 0x509600
ShadowMat g_shadowCarWorld;           // 0x5095c0
ShadowMat g_shadowLightToObject;      // 0x509580
Vec3 g_shadowAxisX;                   // 0x509570
Vec3 g_shadowAxisY;                   // 0x509560
ShadowAxes g_shadowAxes;              // 0x509540
ShadowPlane g_shadowPlanes[3];        // 0x509500

// FUNCTION: RALLYTROPHY 0x46feb0
// SYMBOL: _$E21
typedef void Generated_46feb0();

// FUNCTION: RALLYTROPHY 0x46fec0
// SYMBOL: _$E18
typedef void Generated_46fec0();

// FUNCTION: RALLYTROPHY 0x46fed0
// SYMBOL: _$E20
typedef void Generated_46fed0();

// FUNCTION: RALLYTROPHY 0x46fee0
// SYMBOL: _$E19
typedef void Generated_46fee0();

// FUNCTION: RALLYTROPHY 0x46fef0
// SYMBOL: _$E26
typedef void Generated_46fef0();

// FUNCTION: RALLYTROPHY 0x46ff00
// SYMBOL: _$E23
typedef void Generated_46ff00();

// FUNCTION: RALLYTROPHY 0x46ff20
// SYMBOL: _$E25
typedef void Generated_46ff20();

// FUNCTION: RALLYTROPHY 0x46ff30
// SYMBOL: _$E24
typedef void Generated_46ff30();

// FUNCTION: RALLYTROPHY 0x46ff50
// SYMBOL: _$E31
typedef void Generated_46ff50();

// FUNCTION: RALLYTROPHY 0x46ff60
// SYMBOL: _$E28
typedef void Generated_46ff60();

// FUNCTION: RALLYTROPHY 0x46ff70
// SYMBOL: _$E30
typedef void Generated_46ff70();

// FUNCTION: RALLYTROPHY 0x46ff80
// SYMBOL: _$E29
typedef void Generated_46ff80();

// FUNCTION: RALLYTROPHY 0x46ff90
// SYMBOL: _$E36
typedef void Generated_46ff90();

// FUNCTION: RALLYTROPHY 0x46ffa0
// SYMBOL: _$E33
typedef void Generated_46ffa0();

// FUNCTION: RALLYTROPHY 0x46ffb0
// SYMBOL: _$E35
typedef void Generated_46ffb0();

// FUNCTION: RALLYTROPHY 0x46ffc0
// SYMBOL: _$E34
typedef void Generated_46ffc0();

// FUNCTION: RALLYTROPHY 0x46ffd0
// SYMBOL: _$E41
typedef void Generated_46ffd0();

// FUNCTION: RALLYTROPHY 0x46ffe0
// SYMBOL: _$E38
typedef void Generated_46ffe0();

// FUNCTION: RALLYTROPHY 0x46fff0
// SYMBOL: _$E40
typedef void Generated_46fff0();

// FUNCTION: RALLYTROPHY 0x470000
// SYMBOL: _$E39
typedef void Generated_470000();

// FUNCTION: RALLYTROPHY 0x470010
// SYMBOL: _$E46
typedef void Generated_470010();

// FUNCTION: RALLYTROPHY 0x470020
// SYMBOL: _$E43
typedef void Generated_470020();

// FUNCTION: RALLYTROPHY 0x470030
// SYMBOL: _$E45
typedef void Generated_470030();

// FUNCTION: RALLYTROPHY 0x470040
// SYMBOL: _$E44
typedef void Generated_470040();

// FUNCTION: RALLYTROPHY 0x470050
// SYMBOL: _$E51
typedef void Generated_470050();

// FUNCTION: RALLYTROPHY 0x470060
// SYMBOL: _$E48
typedef void Generated_470060();

// FUNCTION: RALLYTROPHY 0x470070
// SYMBOL: _$E50
typedef void Generated_470070();

// FUNCTION: RALLYTROPHY 0x470080
// SYMBOL: _$E49
typedef void Generated_470080();

// FUNCTION: RALLYTROPHY 0x470090
// SYMBOL: _$E56
typedef void Generated_470090();

// FUNCTION: RALLYTROPHY 0x4700a0
// SYMBOL: _$E53
typedef void Generated_4700a0();

// FUNCTION: RALLYTROPHY 0x4700b0
// SYMBOL: _$E55
typedef void Generated_4700b0();

// FUNCTION: RALLYTROPHY 0x4700c0
// SYMBOL: _$E54
typedef void Generated_4700c0();

// FUNCTION: RALLYTROPHY 0x4700d0
// SYMBOL: _$E61
typedef void Generated_4700d0();

// FUNCTION: RALLYTROPHY 0x4700e0
// SYMBOL: _$E58
typedef void Generated_4700e0();

// FUNCTION: RALLYTROPHY 0x4700f0
// SYMBOL: _$E60
typedef void Generated_4700f0();

// FUNCTION: RALLYTROPHY 0x470100
// SYMBOL: _$E59
typedef void Generated_470100();

// FUNCTION: RALLYTROPHY 0x470110
// SYMBOL: _$E66
typedef void Generated_470110();

// FUNCTION: RALLYTROPHY 0x470120
// SYMBOL: _$E63
typedef void Generated_470120();

// FUNCTION: RALLYTROPHY 0x470130
// SYMBOL: _$E65
typedef void Generated_470130();

// FUNCTION: RALLYTROPHY 0x470140
// SYMBOL: _$E64
typedef void Generated_470140();

// FUNCTION: RALLYTROPHY 0x470150
// SYMBOL: _$E71
typedef void Generated_470150();

// FUNCTION: RALLYTROPHY 0x470160
// SYMBOL: _$E68
typedef void Generated_470160();

// FUNCTION: RALLYTROPHY 0x470180
// SYMBOL: _$E70
typedef void Generated_470180();

// FUNCTION: RALLYTROPHY 0x470190
// SYMBOL: _$E69
typedef void Generated_470190();




// One colour table: the light-falloff curve of one channel (`dim` = 0.9 * channel) sampled at i / 255, zero beyond
// 1 - channel; a black channel clears the table.
// fakematch: `c` and `i` are the caller's locals passed by reference: the original keeps one channel
// copy and one loop counter for all three tables (function-scope variables, most likely three written-out loops),
// while `limit` is local to each loop.
static __forceinline void BuildLut(BYTE* lut, const float& channel, float dim, float& c, int& i)
{
    float limit;
    c = channel;
    if (channel == 0.0f) {
        memset(lut, 0, 256);
        return;
    }
    limit = 1.0f - channel;
    for (i = 0; i < 256; i++) {
        float f = (float)i * (1.0f / 255.0f);
        if (f > limit)
            lut[i] = 0;
        else
            lut[i] = (BYTE)FloatToInt((dim / (f + c) - dim) * 255.0f);
    }
}

// original: FUN_004701b0
// FUNCTION: RALLYTROPHY 0x4701b0
// Builds the three 256-entry colour tables (B, G, R) from the light colour.
// `c` and the loop counter are function-scope locals shared by the three loops; only `limit` is per-loop.
// History: analysis/history/unk_46fdf0.md
void BuildColourLuts(const Vec3* light)
{
    g_shadowLight.r = light->x;
    g_shadowLight.g = light->y;
    g_shadowLight.average = (light->y + light->y + light->x) * (1.0f / 3.0f);
    g_shadowLight.b = light->z;
    Vec3 dim;
    float c;
    int i;
    dim.x = light->x * 0.9f;
    dim.y = light->y * 0.9f;
    dim.z = light->z * 0.9f;
    BuildLut(g_shadowLutR, g_shadowLight.r, dim.x, c, i);
    BuildLut(g_shadowLutG, g_shadowLight.g, dim.y, c, i);
    BuildLut(g_shadowLutB, g_shadowLight.b, dim.z, c, i);
}

// original: FUN_004703c0
// FUNCTION: RALLYTROPHY 0x4703c0
// The arrays are assigned and read through this->mesh (not the local from new Mesh): VC6 then reloads
// mesh->vertices after the second operator new instead of forwarding the stored pointer. The loop keeps one vertex
// pointer v that is reassigned from mesh->vertices inside the body, with offset-first address sums.
ParallelShadow::ParallelShadow()
{
    sysTexture = 0;
    SetBaked(1);
    boundsA.flags &= 0xfc; // 2026-12-15 (iteration 237): SceneNode::boundsA.flags (was flagsCC)
    flags |= 1;
    ready = 0;
    MeshChunk* m = new MeshChunk;
    mesh = m;
    m->material = &spriteA;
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
    id = 1; // 2026-12-15 (iteration 237): SceneNode::id (was unk8)
}

// original: FUN_00470540
// FUNCTION: RALLYTROPHY 0x470540
// SYMBOL: ??_GParallelShadow@@UAEPAXI@Z
typedef void Generated_470540();

// original: FUN_00470560
// FUNCTION: RALLYTROPHY 0x470560
ParallelShadow::~ParallelShadow()
{
    delete mesh;
    delete sysTexture;
    delete spriteA.texture;
}

// 2026-12-18 (iteration 264): the colour setter is the shared Sprite::SetColor (include/sprite.h). Old text:
#if 0
// A Sprite colour (r, g, b, a) set through float arguments, as the engine's inline setter would.
static inline void SetColour(float* c, float r, float g, float b, float a)
{
    c[0] = r;
    c[1] = g;
    c[2] = b;
    c[3] = a;
}
#endif

// original: FUN_00470610
// FUNCTION: RALLYTROPHY 0x470610
// The four colour quads go through an inline setter with float parameters (SetColour); no volatile stores.
// 2026-12-18 (iteration 264): SetColour is the shared Sprite::SetColor (include/sprite.h).
// unk18/unk24 = 1 are written before the first quad. Allocates the shadow texture: a render target when the device
// can draw into textures, else a texture filled by the software rasteriser through a system-memory copy.
// History: analysis/history/unk_46fdf0.md
void ParallelShadow::Create(RenderDevice* device, int size)
{
    VidDevice* textures = device->textures;
    Texture* tex = new Texture("ParallelShadow");
    spriteA.texture = tex;
    int w = size;
    int h = size;
    if (g_renderOptions.renderToTexture) {
        spriteA.srcBlend = 1;
        spriteA.alphaOp = 1;
        Sprite::SetColor(spriteA.diffuse, 0, 0, 0, 1.0f);
        Sprite::SetColor(spriteA.emissive, 0, 0, 0, 0);
        Sprite::SetColor(spriteA.ambient, 0, 0, 0, 0);
        spriteA.destBlend = 3;
        spriteA.colorOp = 7;
        spriteA.flags = 0xe;
        spriteA.zBias = 8;
        spriteA.materialSources = 0xb;
        Sprite::SetColor(spriteA.specular, 0, 0, 0, 0);
        spriteA.fogColorMode = 2;
        spriteA.effect = 0;
        if (textures->MakeRenderTarget(tex, w, h, 0)) {
            ready = 1;
        }
    } else {
        spriteA.srcBlend = 1;
        spriteA.alphaOp = 1;
        Sprite::SetColor(spriteA.diffuse, 0, 0, 0, 1.0f);
        Sprite::SetColor(spriteA.emissive, 0, 0, 0, 0);
        Sprite::SetColor(spriteA.ambient, 0, 0, 0, 0);
        spriteA.destBlend = 3;
        spriteA.colorOp = 7;
        spriteA.flags = 0xe;
        spriteA.zBias = 8;
        spriteA.materialSources = 0xb;
        Sprite::SetColor(spriteA.specular, 0, 0, 0, 0);
        spriteA.fogColorMode = 2;
        spriteA.effect = 0;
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


// original: FUN_004708e0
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

inline void CrossInto(const Vec3* a, const Vec3* b, Vec3* out)
{
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}

inline float Dot(const Vec3& a, const Vec3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

struct Quad4 { float a, b, c, d; };
// 2026-12-19 (iteration 272): row `row` of a node's world matrix (right, up, forward), the shape of Camera::Right / Up / Forward.
#if 0 // 2026-12-20 (iteration 281): SceneTransform::Row (include/scene_object.h) is this accessor; Prepare reads lead->world.Row(n). Old line:
static inline Vec3& WorldRow(ModelObject* node, int row) { return *(Vec3*)&node->world.m[row * 4]; }
#endif

// 2026-12-23 (iteration 331): inline in this file (was an ordinary function in src/unk_472c90.cpp, commit 76852f8d): the original expands it in
// the tail of Prepare and calls it at the other two places, and its copy at 0x472c90 stands after this file's initialiser pair
// (0x472c60 / 0x472c80), where the linker puts the inline functions of a file.
// FUNCTION: RALLYTROPHY 0x472c90
inline void SceneTransform::SetInverseOf(const SceneTransform& src)
{
    m[0] = src.m[0];
    m[1] = src.m[4];
    m[2] = src.m[8];
    m[3] = src.m[3];
    m[4] = src.m[1];
    m[5] = src.m[5];
    m[6] = src.m[9];
    m[7] = src.m[7];
    m[8] = src.m[2];
    m[9] = src.m[6];
    m[10] = src.m[10];
    m[11] = src.m[11];
    m[12] = src.m[12];
    m[13] = src.m[13];
    m[14] = src.m[14];
    m[15] = src.m[15];
}

// 2026-12-23 (iteration 317): dot product summed (x + z) + y, the original's association in the plane-0 distance and the light
// matrix's two sets of translation sums (its other sums are z, y, x: DotFromZ).
static inline float DotXZY(const Vec3& a, const Vec3& b)
{
    return (a.x * b.x + a.z * b.z) + a.y * b.y;
}

// 2026-12-22 (iteration 307): dot product summed from the z term down; ParallelShadow::Prepare's three light tests and three plane distances.
static inline float DotFromZ(const Vec3& a, const Vec3& b)
{
    float d = a.z * b.z;
    d += a.y * b.y;
    d += a.x * b.x;
    return d;
}
// 2026-12-23 (iteration 331): moved up from RasteriseObject, forced inline: VC6 regroups the sum to (x + z) + y in Prepare and keeps
// (z + y) + x in RasteriseObject, as the original in both.
static __forceinline float DotZYX(const Vec3& a, const Vec3& b) { return a.z * b.z + a.y * b.y + a.x * b.x; }
// 2026-12-23 (iteration 331, form of iteration 330): the inverse of a rigid transform: transposed rotation, and minus the translation dotted with each row.
static inline void SetInverse(SceneTransform& out, const SceneTransform& m)
{
    out.SetInverseOf(m);
    out.m[12] = -DotZYX(m.Row(0), m.Row(3));
    out.m[13] = -DotZYX(m.Row(1), m.Row(3));
    out.m[14] = -DotZYX(m.Row(2), m.Row(3));
}
// 2026-12-23 (iteration 331): the last column (0, 0, 0, 1) of a rigid transform, for both light matrices below.
static inline void SetAffineColumn(SceneTransform& out)
{
    out.m[3] = out.m[7] = out.m[11] = 0.0f;
    out.m[15] = 1.0f;
}
// FUNCTION: RALLYTROPHY 0x470940
// Sets up the shadow volume of a caster for this frame: the three box sides that face the light, the light-space matrices and extents, and the side planes.
// 2026-12-23 (iteration 332): 15 -> EXACT (3336 bytes, x87check 0 of 54). Traced and computed: (1) light tests 1 and 2: exactly six symbols between dir (9) and fwd
// (16), four of them with an address expression (dir.z's number is then 1242, mod 4 = 2, and up->z's is 1338). References declared there cost no
// code: LightRow(0), the right row, the box minimum and maximum (expressions), the box itself and the named 0.01f (symbols only). (2) Test 3: no set
// of references makes its z term right; reading LightRow(2) there directly, not through dir, gives it an address of its own that sorts first. (3) Plane 0:
// x before z needs number(c.z) + 2 * number(DAT_00509508) >= 2048; the numbers come in blocks of 32 in the order the pools run out, five more
// symbols pushed the sum to 1960. fakematch: 2026-12-23 (iteration 332): what repairs (3) was found by a grid of 256 readable forms: the caster loop reads
// casters[i] without a local. The six names are a computed set, not evidence of the authors' declarations.
// 2026-12-24 (iteration 340): one storage for the planes (g_shadowPlanes) and for centre and radius, still EXACT; five of the six names above and the named dir
// are gone. Traced: with the rows read directly, the two arguments of a light test are the last number of one symbol block and the first of the next, which is
// the original's order of tests 1 and 2 with nothing declared. Test 3 needs the light row numbered after the caster's row: only `right` is named.
// History: analysis/history/unk_46fdf0.md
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
        // 2026-12-24 (iteration 340): no named rows, box corners or margin here (previous lines: commit 14e29c31).
        // Keep the source products in the target's observed z/y/x accumulator order.
        if (DotFromZ(lead->world.Row(2), LightRow(2)) <= 0.0f) {
            g_shadowPlanes[0].normal = lead->world.Row(2);
            c = lead->position;
            c += lead->world.Row(2) * (lead->boundsA.b.z + 0.01f);
        } else {
            g_shadowPlanes[0].normal = -lead->world.Row(2);
            c = lead->position;
            c += lead->world.Row(2) * (lead->boundsA.a.z - 0.01f);
        }
        // 2026-12-20 (iteration 278): explicit parentheses keep the original's association (c.x * n.x + c.z * n.z) + c.y * n.y; written
        // without them VC6 re-associates the chain to (z + y) + x (a different rounding; match.py and insdiff mask the global operands, so
        // only the resolved listing shows it). The same holds for the six translation sums below and two sums in ProjectMeshes. Old line:
#if 0
        DAT_0050950c = c.x * DAT_00509500.x + c.z * DAT_00509500.z + c.y * DAT_00509500.y;
#endif
        // 2026-12-23 (iteration 317): plane 0 and the translation sums through DotXZY (199 -> 167 differing) (previous lines: commit ee7ce195).
        g_shadowPlanes[0].dist = DotXZY(g_shadowPlanes[0].normal, c);

        if (DotFromZ(lead->world.Row(1), LightRow(2)) <= 0.0f) {
            g_shadowPlanes[1].normal = lead->world.Row(1);
            c = lead->position;
            c += lead->world.Row(1) * (lead->boundsA.b.y + 0.01f);
        } else {
            g_shadowPlanes[1].normal = -lead->world.Row(1);
            c = lead->position;
            c += lead->world.Row(1) * (lead->boundsA.a.y - 0.01f);
        }
        g_shadowPlanes[1].dist = DotFromZ(g_shadowPlanes[1].normal, c);

        // fakematch: 2026-12-24 (iteration 340): only this row has a name (the two above are read directly), for its symbol number (see the note above the function).
        const Vec3& right = lead->world.Row(0);
        if (DotFromZ(right, LightRow(2)) <= 0.0f) {
            g_shadowPlanes[2].normal = right;
            c = lead->position;
            c += right * (lead->boundsA.b.x + 0.01f);
        } else {
            g_shadowPlanes[2].normal = -right;
            c = lead->position;
            c += right * (lead->boundsA.a.x - 0.01f);
        }
        g_shadowPlanes[2].dist = DotFromZ(g_shadowPlanes[2].normal, c);
        Vec3 lo = lead->boundsA.a;
        Vec3 hi = lead->boundsA.b;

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
        ScenePoint half;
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
        // 2026-12-20 (iteration 278): the zero column as one chained assignment (stores m[11], m[7], m[3], the original's order, as
        // SceneTransform::Identity writes its rows) and the translation sums with the original's association (see the plane-0 sum). Old lines:
#if 0
        DAT_00509680.m[3] = 0.0f;
        DAT_00509680.m[7] = 0.0f;
        DAT_00509680.m[11] = 0.0f;
        DAT_00509680.m[15] = 1.0f;
        DAT_00509640.SetInverseOf(DAT_00509680);
        DAT_00509640.m[12] = -(DAT_00509680.m[12] * DAT_00509680.m[0] + DAT_00509680.m[14] * DAT_00509680.m[2] + DAT_00509680.m[13] * DAT_00509680.m[1]);
        DAT_00509640.m[13] = -(DAT_00509680.m[12] * DAT_00509680.m[4] + DAT_00509680.m[14] * DAT_00509680.m[6] + DAT_00509680.m[13] * DAT_00509680.m[5]);
        DAT_00509640.m[14] = -(DAT_00509680.m[12] * DAT_00509680.m[8] + DAT_00509680.m[14] * DAT_00509680.m[10] + DAT_00509680.m[13] * DAT_00509680.m[9]);
#endif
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
        g_shadowRadius = lead->boundsA.d;
        g_shadowAxisX = LightRow(0);
        g_shadowHalfHeight = maxY * 1.01f;
        g_shadowScaleX = 0.5f / g_shadowHalfWidth;
        g_shadowScaleY = 0.5f / g_shadowHalfHeight;
        g_shadowAxisY = -LightRow(1);
        g_shadowAxes.u = g_shadowAxisX * g_shadowScaleX;
        g_shadowAxes.v = g_shadowAxisY * g_shadowScaleY;

        // 2026-12-18 (iteration 266): the context's scene roots (were `views`, ViewManager*). Old lines:
#if 0
        int n = context->views.m_count;
        for (int v = 0; v < n; v++) {
            ModelObject* o = (ModelObject*)context->views.m_data[v];
#endif
        // 2026-12-24 (iteration 340): no local for the count (identical code, one symbol less; previous lines: commit 14e29c31).
        for (int v = 0; v < context->roots.m_count; v++) {
            ModelObject* o = (ModelObject*)context->roots.m_data[v];
            if (o->IsCurrent() && o->type == 1 && (o->flags & 4) && o->triangleCache != 0) {
                const Vec3& centre = g_shadowCentre;
                Vec3 d; d.x = centre.x - o->boundsA.c.x; d.y = centre.y - o->boundsA.c.y; d.z = centre.z - o->boundsA.c.z;
                float r = g_shadowRadius + o->boundsA.d;
                // 2026-12-23 (iteration 320): the same z, y, x dot helper as the other six (identical bytes; previous lines, chained: commit
                // ec81b350).
                float dist = DotFromZ(d, LightRow(2));
                if (dist >= -r) {
                    d -= dist * LightRow(2);
                    if (d.z * d.z + d.y * d.y + d.x * d.x <= r * r)
                        ProjectMeshes(o);
                }
            }
        }
        // 2026-12-20 (iteration 278): the tail is an early return when no triangle was projected (was `if (g_shadowTriangleCount != 0) { ... }`
        // around the same statements, one indent deeper; previous text: d3332be). The return reaches the function exit, which is why the
        // original saves edi at entry (before the ready test) and restores esi right after the roots loop.
        if (g_shadowTriangleCount == 0)
            return;
        flags &= 0xfe;
        mesh->vertexCount = g_shadowVertexCount;
        mesh->triangleCount = g_shadowTriangleCount;
        g_shadowView.right = g_shadowAxisX;
        g_shadowView.up = -g_shadowAxisY;
        __asm {
            mov ecx, offset g_shadowView
            mov edx, offset g_shadowView + 0x10
            mov eax, offset g_shadowView + 0x20
            fld dword ptr [ecx+4]
            fmul dword ptr [edx+8]
            fld dword ptr [ecx+8]
            fmul dword ptr [edx]
            fld dword ptr [ecx]
            fmul dword ptr [edx+4]
            fld dword ptr [ecx+8]
            fmul dword ptr [edx+4]
            fld dword ptr [ecx]
            fmul dword ptr [edx+8]
            fld dword ptr [ecx+4]
            fmul dword ptr [edx]
            fxch st(2)
            fsubp st(5), st
            fsubp st(3), st
            fsubp st(1), st
            fxch st(2)
            fstp dword ptr [eax]
            fstp dword ptr [eax+4]
            fstp dword ptr [eax+8]
        }
        // 2026-12-20 (iteration 278): the light matrix's last column / translation and its inverse written row by row (the zero column
        // chained as above): VC6 then stores every integer word in the original's order. The translation sums keep the original's
        // association (x + z) + y (see the plane-0 sum). The old statements (store order found by a hill climb on the other association), one
        // indent deeper inside the old `if (g_shadowTriangleCount != 0)`:
#if 0
            DAT_00509640.m[8] = DAT_00509680.m[2];
            DAT_00509680.m[7] = 0.0f;
            DAT_00509640.m[12] = -(g_shadowCentre.x * DAT_00509680.m[0] + g_shadowCentre.z * DAT_00509680.m[2] + g_shadowCentre.y * DAT_00509680.m[1]);
            DAT_00509680.m[11] = 0.0f;
            DAT_00509680.m[15] = 1.0f;
            DAT_00509680.m[12] = g_shadowCentre.x;
            DAT_00509640.m[1] = DAT_00509680.m[4];
            DAT_00509680.m[14] = g_shadowCentre.z;
            DAT_00509680.m[13] = g_shadowCentre.y;
            DAT_00509640.m[4] = DAT_00509680.m[1];
            DAT_00509640.m[3] = 0.0f;
            DAT_00509640.m[6] = DAT_00509680.m[9];
            DAT_00509640.m[2] = DAT_00509680.m[8];
            DAT_00509640.m[5] = DAT_00509680.m[5];
            DAT_00509680.m[3] = 0.0f;
            DAT_00509640.m[0] = DAT_00509680.m[0];
            DAT_00509640.m[9] = DAT_00509680.m[6];
            DAT_00509640.m[7] = 0.0f;
            DAT_00509640.m[10] = DAT_00509680.m[10];
            DAT_00509640.m[13] = -(g_shadowCentre.x * DAT_00509680.m[4] + g_shadowCentre.z * DAT_00509680.m[6] + g_shadowCentre.y * DAT_00509680.m[5]);
            DAT_00509640.m[14] = -(g_shadowCentre.x * DAT_00509680.m[8] + g_shadowCentre.z * DAT_00509680.m[10] + g_shadowCentre.y * DAT_00509680.m[9]);
            DAT_00509640.m[11] = 0.0f;
            DAT_00509640.m[15] = 1.0f;
#endif
        SetAffineColumn(g_shadowView);
        g_shadowView.position = g_shadowCentre;
        SetInverse(g_shadowViewInverse, g_shadowView);
        *(Quad4*)spriteB.emissive = *(Quad4*)&g_shadowLight;
        spriteB.emissive[0] *= 0.9f;
        spriteB.diffuse[0] = 0.0f;
        spriteB.diffuse[1] = 0.0f;
        spriteB.diffuse[2] = 0.0f;
        spriteB.diffuse[3] = 0.0f;
        spriteB.emissive[1] *= 0.9f;
        spriteB.materialSources = 0xf;
        spriteB.flags = 2;
        spriteB.ambient[0] = 0.0f;
        spriteB.ambient[1] = 0.0f;
        spriteB.ambient[2] = 0.0f;
        spriteB.ambient[3] = 0.0f;
        spriteB.colorOp = 3;
        spriteB.emissive[2] *= 0.9f;
        spriteB.alphaOp = 1;
        spriteB.emissive[3] *= 0.9f;
        if (g_renderOptions.renderToTexture)
            RenderToTexture(lead);
        else
            RasteriseSoftware(lead);
    }
}

// original: FUN_00471650
// FUNCTION: RALLYTROPHY 0x471650
// Software back end: fills the system texture, rasterises the lead object and the four casters, uploads.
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
    unsigned r = FloatToInt(spriteB.emissive[0] * 255.0f);
    unsigned g = FloatToInt(spriteB.emissive[1] * 255.0f);
    unsigned b = FloatToInt(spriteB.emissive[2] * 255.0f);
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
    spriteA.texture->CopyFrom(sysTexture, 0, 0);
}

// original: FUN_004717e0
// FUNCTION: RALLYTROPHY 0x4717e0
// Hardware back end: renders the casters orthographically into the render-target texture.
void ParallelShadow::RenderToTexture(ModelObject* lead)
{
    ShadowTarget* target = (ShadowTarget*)spriteA.texture;
    void* handle = target->unk18;
    void* view = target->unk1c;
    if (!handle || !view) {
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
    g_renderDevice->SetRenderTarget(spriteA.texture, 0, 0, 0);
    ColorF white(1.0f, 1.0f, 1.0f, 1.0f);
    g_renderDevice->SetClearColor(white);
    if (g_renderDevice->BeginScene()) {
        g_renderDevice->SetRenderState(5, 0);
        g_renderDevice->SetDepthFunc(8);
        g_renderDevice->Clear(1);
        g_renderDevice->SetWorldMatrix(g_shadowCarWorld.m, 0);
        g_renderDevice->SetCameraMatrix(g_shadowView.m, 0);
        g_renderDevice->SetOrtho(proj.m, 1.0f, 1.0f, 100.0f, 1);
        g_renderDevice->SetMaterial(&spriteB);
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


// Adds a caster vertex to the output mesh unless its remap slot already holds an index.
// 2026-12-23 (iteration 330): one exit, __forceinline (plain inline: the budget refuses calls inside it). Previous lines: commit 0acd26a1.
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

// Signed distance of a point from one of the planes that bound the shadow.
static __forceinline float PlaneDistance(const ShadowPlane& plane, const Vec3& p)
{
    return p.x * plane.normal.x + p.y * plane.normal.y + p.z * plane.normal.z - plane.dist;
}

// FUNCTION: RALLYTROPHY 0x471ab0
// Projects a model along the light: collects the triangles that face away from it and lie inside the shadow volume, with their colours and texture coordinates.
// 2026-12-23 (iteration 330): 597 -> EXACT (1788 bytes). Computed: the first plane test's order (x + y) + z, the planes pointer ahead of v0, and that the count
// of shared expressions before v0 had to change by one (operand keys go by number mod 4). fakematch: 2026-12-23 (iteration 330): WHICH neutral form supplies
// the count was found by a grid (336 combinations of references and declaration places, then 451 with the steps of `d`; one exact): references for the face, the
// sphere and the planes, declared first, and `d` summed in three steps. Previous lines: commit 0acd26a1.
// History: analysis/history/unk_46fdf0.md
void ParallelShadow::ProjectMeshes(ModelObject* obj)
{
    unsigned i = 0;
    obj->meshes.At(i);
    MeshTriangleCache* table = obj->triangleCache;
    MeshNode* node = obj->meshes.At(i);
    // 2026-12-22 (iteration 310): vector::size() (the written-out test is its body): raw insdiff -/+ 324 -> 317, --norm 236 -> 213, 1788 -> 1787
    // bytes (original 1788), 1080 -> 1134 differing positionally. Previous line: commit 5acfd786.
    unsigned count = node->chunks.size();
    for (i = 0; i < count; i++) {
        MeshChunk* mesh = node->chunks[i];
        if (mesh->material->destBlend != 1) {
            continue;
        }
        TriangleRecord* f = table->records[i];
        unsigned nv = mesh->vertexCount;
        unsigned nf = mesh->triangleCount;
        // 2026-12-23 (iteration 320): mesh->count named at both uses, as in the exact RasteriseObject (no `nv` local). Previous lines:
        // commit ec81b350.
        if (nv > 0x4000) {
            continue;
        }
        memset(g_shadowRemap, 0xff, nv * 2);
        WORD* idx = mesh->indices;
        SceneVertex* verts = mesh->vertices;
        // 2026-12-19 (iteration 274): the circle is the SceneSphere (previous line `float* cp = &table->records[i]->circle.center_radius[2];`: commit 893319e).
        // 2026-12-22 (iteration 312): one record pointer stepped with j, the circle by reference (was a hand-written `cp` cursor beside
        // `faces[j]`): VC6 makes the second pointer itself, as in the original.
        for (unsigned j = 0; j < nf; j++, f++, idx += 3) {
            // 2026-12-20 (iteration 278): parentheses keep the original's association (z + y) + x here and (x + y) + z in the v0 plane test
            // below (unparenthesised VC6 re-associated them to (x + z) + y and (z + y) + x). Old lines:
#if 0
            float dn = f->normal[2] * LightRow(2).z + f->normal[1] * LightRow(2).y + f->normal[0] * LightRow(2).x;
                if (pl->nx * v0->position.x + v0->position.y * pl->ny + v0->position.z * pl->nz - pl->d > 0.0f
#endif
            // 2026-12-23 (iteration 320): the light row is named once per face: the original takes its address one time (`lea ecx,[this+0x230]`
            // after the first product) and reads dn, d through ecx and passes it to the operator*. Previous lines: commit ec81b350.
            const TriangleRecord& face = *f;
            const ShadowPlane* planes = g_shadowPlanes;
            // fakematch: 2026-12-24 (iteration 340): the radius by reference and dn through DotFromZ, for the count of shared expressions (was a reference to
            // centre and radius as one struct; they are two variables, only the centre has an initialiser). Previous lines: commit 14e29c31.
            const float& radius = g_shadowRadius;
            const Vec3& light = LightRow(2);
            float dn = DotFromZ(face.normal, light);
            if (!(*(unsigned*)&dn & 0x80000000)) {
                continue;
            }
            float faceRadius = face.circle.radius;
            const Vec3& center = face.circle.center;
            Vec3 o;
            o.x = g_shadowCentre.x - center.x;
            o.y = g_shadowCentre.y - center.y;
            o.z = g_shadowCentre.z - center.z;
            float s = radius + faceRadius;
            float d = o.z * light.z;
            d = o.y * light.y + d;
            d = o.x * light.x + d;
            if (d > s) {
                continue;
            }
            o -= d * light;
            if ((o.z * o.z + o.y * o.y) + o.x * o.x > s * s) {
                continue;
            }
            WORD n0, n1, n2;
            SceneVertex* v0 = verts + idx[0];
            SceneVertex* v1 = verts + idx[1];
            SceneVertex* v2 = verts + idx[2];
            // 2026-12-23 (iteration 330): the first test is (x + y) + z in the original, the other two (z + y) + x. Previous lines: commit 0acd26a1.
            bool outside = false;
            for (int k = 0; k < 3; k++) {
                if ((v0->position.x * planes[k].normal.x + v0->position.y * planes[k].normal.y) + v0->position.z * planes[k].normal.z - planes[k].dist > 0.0f
                    && PlaneDistance(planes[k], v1->position) > 0.0f
                    && PlaneDistance(planes[k], v2->position) > 0.0f) {
                    outside = true;
                    break;
                }
            }
            if (outside) {
                continue;
            }
            n0 = EmitVertex(idx[0], v0);
            n1 = EmitVertex(idx[1], v1);
            n2 = EmitVertex(idx[2], v2);
            *g_shadowIndexOut++ = n0;
            *g_shadowIndexOut++ = n1;
            *g_shadowIndexOut++ = n2;
            g_shadowTriangleCount++;
        }
    }
}

// Scan-converter statics (0x5094d0-0x50953c).
ProjVertex* g_tri[3];                  // 0x5094d0
static int s_rowsB;                    // 0x5094dc: rows left on edge B
static int s_stepB;                    // 0x5094e0: x step per row of edge B (16.16)
static int s_xB;                       // 0x5094e4: current x of edge B
static int s_rowsA;                    // 0x5094e8
static int s_stepA;                    // 0x5094ec
static int s_xA;                       // 0x5094f0
static int s_idxA;                     // 0x5094f4: vertex edge A starts at
static int s_idxB;                     // 0x5094f8
static ProjVertex** s_tri;             // 0x5094fc
int g_fillColor32;                     // 0x509530
WORD g_fillColor16;                    // 0x509534
int g_pitch;                           // 0x509538
BYTE* g_scanline;                      // 0x50953c

static const float kInvFixed = 1.0f / 65536.0f; // 0x4e1fc0

static const float kFixedOne = 65536.0f; // 0x4e1ff4
static const float kTwo = 2.0f;          // 0x4e1b44

// 2026-12-22 (iteration 296): a dot product summed z, y, x, the spelling of the exact sibling 0x41a890's PlaneD
// (src/unk_419f00.cpp: `return a.z * n.z + a.y * n.y + a.x * n.x;`). RasteriseObject's g_origin is minus the
// translation row dotted with each rotation row.

// original: FUN_004721b0
// FUNCTION: RALLYTROPHY 0x4721b0
// Projects the back-facing triangles of a caster's meshes into the shadow plane (16.16 fixed point) and
// fills them into the locked shadow surface.
// Exact 2026-12-22 (iteration 296, NOTES "Iteration 296 (RasteriseObject, Sky::Update)"): g_origin is minus the translation row
// dotted with each rotation row through the inline DotZYX, and the scale / shift block names the matrix entries directly
// (DAT_00509600.m[k]). By the operand-order rule (NOTES iterations 293 / 295) the entries reached only through the inline
// helper rank above the directly named ones, which gives the original's g_origin loads (translation first, m[6] / m[10]
// before m[14]); written out with `float* m` the sums load the row element first (with the helper too: other orders). The
// same IL also moves the At() call's `push 0` / `lea ecx` to the original's place after the m[12] store: VC6 schedules
// in fixed-size windows counted from the function start (probes: 82-84 instructions before the push in every variant,
// the original 89), and the inline dots take fewer window units than the written-out sums.
// History: analysis/history/unk_46fdf0.md
void ParallelShadow::RasteriseObject(ModelObject* obj)
{
    g_shadowObjectToLight.Multiply(&obj->world, &g_shadowViewInverse);
    // 2026-12-23 (iteration 331): g_origin 0x5095b0 is row 3 of DAT_00509580, so SetInverse writes it (previous lines: commit 76852f8d).
    SetInverse(g_shadowLightToObject, g_shadowObjectToLight);
    VidImage* surf = surface;
    int half = surf->width >> 1;
    // 2026-12-22 (iteration 296): `float* m = DAT_00509600.m;` stood here (commit 130df80); it is now declared after the scale /
    // shift block, for the projections in the triangle loop that read the scaled matrix.
    // 2026-12-20 (iteration 279 merge): behaviour fix -- the original keeps (a + b) + c in the g_origin sums and the v2 projection;
    // VC6 re-associated ours (found with insdiff --resolve / x87check --resolve, iteration 279 sweep). Previous lines without the inner
    // parentheses: commit d8a61fb.
#if 0 // 2026-12-22 (iteration 296): g_origin through DotZYX (same (z + y) + x sums, x87check 0 regrouped; the original's operand
      // loads and the At() call placement, see the notes above the function). Old lines (commit 130df80):
    g_origin.x = -((m[14] * m[2] + m[13] * m[1]) + m[12] * m[0]);
    g_origin.y = -((m[6] * m[14] + m[5] * m[13]) + m[4] * m[12]);
    g_origin.z = -((m[10] * m[14] + m[9] * m[13]) + m[8] * m[12]);
#endif
    float h = (float)half;
    float t = (float)half - kTwo;
    float a = t / g_shadowHalfWidth;
    float b = t / g_shadowHalfHeight;
#if 0 // 2026-12-22 (iteration 296): the scale / shift block names the global matrix's entries directly (same operations). Old lines
      // (commit 130df80), the first seven:
    m[0] *= a;
    m[4] *= a;
    m[8] *= a;
    m[12] *= a;
    m[1] *= b;
    m[5] *= b;
    m[9] *= b;
#endif
    g_shadowObjectToLight.m[0] *= a;
    g_shadowObjectToLight.m[4] *= a;
    g_shadowObjectToLight.m[8] *= a;
    g_shadowObjectToLight.m[12] *= a;
    g_shadowObjectToLight.m[1] *= b;
    g_shadowObjectToLight.m[5] *= b;
    g_shadowObjectToLight.m[9] *= b;
#if 0 // 2026-12-21 (iteration 285): the one-use temp m13Scaled dropped; the y row scale and the translation are written as the
      // scale-then-shift they are (identical bytes: VC6 forwards the m[13] store into the `+= h`). Old lines (commit 58c078a):
    float m13Scaled = -(b * m[13]);
    m[12] += h;
    m[13] = m13Scaled + h;
#endif
#if 0 // 2026-12-22 (iteration 296): as above, the last three (commit 130df80):
    m[13] = -(b * m[13]);
    m[12] += h;
    m[13] += h;
#endif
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
            // 2026-12-21 (iteration 284): e1 / e2 renamed edge1 / edge2 (the two triangle edges from v0); previous lines: commit f1e7bcc.
            // The two edges have equal reference counts, and VC6 breaks that frame-slot tie by the names (as Sky::Update's sun / wide /
            // high, NOTES iteration 257): edge1 / edge2 (and edgeA / edgeB) give the original's e1 -0x58 / e2 -0x64.
            Vec3 edge1 = *v1;
            edge1.x -= v0->x;
            edge1.y -= v0->y;
            edge1.z -= v0->z;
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
#if 0 // 2026-12-21 (iteration 284): the v2 projection as the accumulator chains of the v0 / v1 blocks above (qa..qd), in the
      // original's load order (m[4] * y first); the same (a + b) + c trees (x87check --sym --resolve --locals 0 regrouped). Old line:
                float x = (m[4] * v2->y + m[0] * v2->x) + m[8] * v2->z + m[12];
#endif
                float qe = m[4] * v2->y; qe = m[0] * v2->x + qe; qe = m[8] * v2->z + qe; float x = qe + m[12];
                p2->x = x;
                p2->fx = FloatToInt(x * kFixedOne);
#if 0 // 2026-12-21 (iteration 284): as x above. Old line:
                float y = m[13] - ((m[5] * v2->y + m[1] * v2->x) + m[9] * v2->z);
#endif
                float qf = m[5] * v2->y; qf = m[1] * v2->x + qf; qf = m[9] * v2->z + qf; float y = m[13] - qf;
                p2->y = y;
                p2->fy = FloatToInt(y * kFixedOne);
            }
            g_tri[2] = p2;
            if (is32bit) {
                FillTriangleFlat(g_tri);
            } else {
                FillTriangle(g_tri);
            }
        }
    }
}

// original: FUN_00472710
// FUNCTION: RALLYTROPHY 0x472710
// 2026-12-24 (iteration 341): plain read of g_fillColor16. Previous lines: commit a8c87605.
// Fill a triangle with the 16-bit colour: scan the two edges row by row (16.16 fixed point).
void FillTriangle(ProjVertex** tri)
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

// original: FUN_004728b0
// FUNCTION: RALLYTROPHY 0x4728b0
// Advance edge A to the next vertex (index + 1, wrapping) and set its row count, x step and start x.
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

// original: FUN_00472970
// FUNCTION: RALLYTROPHY 0x472970
// The same for edge B, walking backwards.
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

// original: FUN_00472a30
// FUNCTION: RALLYTROPHY 0x472a30
void FillTriangleFlat(ProjVertex** tri)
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

// original: FUN_00472bb0
// FUNCTION: RALLYTROPHY 0x472bb0
// Draws every mesh of a caster with the shadow material, in its world matrix.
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

// original: FUN_00472c20
// FUNCTION: RALLYTROPHY 0x472c20
void ParallelShadow::SetLightMatrix(const float* m)
{
    memcpy(lightMatrix.m, m, 0x40);
}

// original: FUN_00472c40
// FUNCTION: RALLYTROPHY 0x472c40
void ParallelShadow::SetCaster(ModelObject* caster, int index)
{
    casters[index] = caster;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x472c60
// SYMBOL: _$E78
typedef void Generated_472c60();

// FUNCTION: RALLYTROPHY 0x472c80
// SYMBOL: _$E77
typedef void Generated_472c80();
