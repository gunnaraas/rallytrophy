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

extern "C" void __cdecl fun_004bd000(void*);

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

#define SHADOW_DEVICE ((ShadowDevice*)DAT_0056b0ac)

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
class EmptyA {
public:
    EmptyA() {}
    ~EmptyA() {}
};

// A 4x4 matrix whose constructor and destructor are out of line (the initialisers jump to them).
class ShadowMat : public SceneTransform {
public:
    ShadowMat();
    ~ShadowMat();
};

static EmptyA s_empty1;
ProjVertex g_proj[0x4000];            // 0x5096f8 (was the file static s_verts; 2026-12-14 iteration 188: one name)
static EmptyA s_empty3;
static ShadowMat s_mat0;
static ShadowMat s_mat1;
static ShadowMat s_mat2;
static ShadowMat s_mat3;
static ShadowMat s_mat4;
static EmptyA s_empty9;
static EmptyA s_empty10;
ShadowPlane g_shadowPlanes[3];        // 0x509500 (was the file static s_planes; 2026-12-14 iteration 188: one name)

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
    DAT_00561af8 = light->x;
    DAT_00561afc = light->y;
    DAT_00561b04 = (light->y + light->y + light->x) * (1.0f / 3.0f);
    DAT_00561b00 = light->z;
    Vec3 dim;
    float c;
    int i;
    dim.x = light->x * 0.9f;
    dim.y = light->y * 0.9f;
    dim.z = light->z * 0.9f;
    BuildLut(g_shadowLutR, DAT_00561af8, dim.x, c, i);
    BuildLut(g_shadowLutG, DAT_00561afc, dim.y, c, i);
    BuildLut(g_shadowLutB, DAT_00561b00, dim.z, c, i);
}

// original: FUN_004703c0
// FUNCTION: RALLYTROPHY 0x4703c0
// The arrays are assigned and read through this->mesh (not the local from new Mesh): VC6 then reloads
// mesh->vertices after the second operator new instead of forwarding the stored pointer. The loop keeps one vertex
// pointer v that is reassigned from mesh->vertices inside the body, with offset-first address sums.
ParallelShadow::ParallelShadow()
{
    sysTexture = 0;
    SetFlag04(1);
    boundsA.flags &= 0xfc; // 2026-12-15 (iteration 237): SceneNode::boundsA.flags (was flagsCC)
    flags |= 1;
    ready = 0;
    Mesh* m = new Mesh;
    mesh = m;
    m->material = &spriteA;
    mesh->vertices = new EffectVertex[0x400];
    mesh->indices = new WORD[0xc00];
    EffectVertex* v = mesh->vertices;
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
void ParallelShadow::Create(ShadowEngine* engine, int size)
{
    ShadowFactory* factory = engine->factory;
    Texture* tex = new Texture("ParallelShadow");
    spriteA.texture = tex;
    int w = size;
    int h = size;
    if (DAT_005012e4) {
        spriteA.unk18 = 1;
        spriteA.unk24 = 1;
        Sprite::SetColor(spriteA.unk40, 0, 0, 0, 1.0f);
        Sprite::SetColor(spriteA.unk60, 0, 0, 0, 0);
        Sprite::SetColor(spriteA.unk70, 0, 0, 0, 0);
        spriteA.unk1c = 3;
        spriteA.unk20 = 7;
        spriteA.unk9c = 0xe;
        spriteA.unka0 = 8;
        spriteA.unk98 = 0xb;
        Sprite::SetColor(spriteA.unk50, 0, 0, 0, 0);
        spriteA.unk3c = 2;
        spriteA.unk38 = 0;
        if (factory->CreateRenderTarget(tex, w, h, 0)) {
            ready = 1;
        }
    } else {
        spriteA.unk18 = 1;
        spriteA.unk24 = 1;
        Sprite::SetColor(spriteA.unk40, 0, 0, 0, 1.0f);
        Sprite::SetColor(spriteA.unk60, 0, 0, 0, 0);
        Sprite::SetColor(spriteA.unk70, 0, 0, 0, 0);
        spriteA.unk1c = 3;
        spriteA.unk20 = 7;
        spriteA.unk9c = 0xe;
        spriteA.unka0 = 8;
        spriteA.unk98 = 0xb;
        Sprite::SetColor(spriteA.unk50, 0, 0, 0, 0);
        spriteA.unk3c = 2;
        spriteA.unk38 = 0;
        int fmt = factory->GetFormat(2, 2);
        factory->AdjustSize(&w, &h, 0);
        format = fmt;
        sysTexture = new Texture("sys");
        sysTexture = factory->CreateSystemTexture(sysTexture, fmt, w, h, 7);
        if (fmt == 4 || fmt == 7) {
            is32bit = 1;
        } else {
            is32bit = 0;
        }
        if (factory->CreateTexture(tex, fmt, w, h, 0x17)) {
            ready = 1;
        }
    }
}


// original: FUN_004708e0
// FUNCTION: RALLYTROPHY 0x4708e0
void ParallelShadow::Render(RenderDevice* device, Camera* camera)
{
    if (!(flags & 3) && ready) {
        device->vf35(mesh->material);
        mesh->unk24 = 0;
        mesh->unk18 = 0;
        device->vf44(1);
        device->vf64(mesh);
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
// NONMATCHING: RALLYTROPHY 0x470940
// 2026-11-18: plain-copy float-local subset search (all 64 subsets of the 6 scalars each for plane0 sum, s1 chain, first dot; plane0 also 6 term orders x 10 subsets): no subset beats baseline 388 (best 387 for s1 cx copy, hunk shape unchanged); fld/fmul roles do not flip for these sites. Source unchanged.
// The sphere-centre and corner transforms are the X87Xform asm helper and the light basis uses inline-asm cross (437 -> 394 differing instructions).
// 3490 vs 3336 bytes. Same calls, constants, EH states and data flow; the frame differs: the original keeps c at ebp-0x18
// (ours -0x28), and its inlined point*matrix transforms and cross product keep their pointer arguments in stack temps
// with the three outputs interleaved; every inline form tried (member, free, Vec3 ctor) is optimised harder.
// Tried 2026-10-30 night: swapped dot-product operand order (inline and via helper, VC6 emits the same x87 order), Vec3 c at function top / after fwd / per-arm copy-init / per-arm assign / per-section block scope / extra dummy Vec3 / explicit named operator* temp; the original has c at ebp-0x18 and the operator* return temp at ebp-0x24 (ours reversed) and block-scoped c fixes the slot but moves the temp to ebp-0x5c, drops c's stores and grows the function to 3520 bytes.
// Tried 2026-11-01 re-pass: audited every float sum against the original fadd order; the plane-offset sum 0x50950c was emitted z,y,x (original x,z,y) and the three dot tests are now chained temps in the original z,y,x association; remaining sum diffs are fld/fmul operand order only (a local copy of the dir field hoists the load, volatile reorders the whole run); frame/slot differences unchanged (3537 vs 3336 bytes).
// 2026-11-13 pass: 260 -> 122 insns differ (3374 -> 3335 vs 3336 bytes): corners' d built per component, 'half' as ScenePoint operator+ (0x419f00), scale calls via ScenePoint (0x40b0c0), sprite colour as a 16-byte Quad4 struct copy, plane-0 sum single expression, 680 centre stores moved before the 640 inverse chain; remaining: corner stores (original loads each lo/hi once and copies registers), x87 fld operand order in plane sums, tail interleave of matrix/const/sprite stores, prologue push edi.
// 2026-11-13 round 2: 122 -> 40 insns differ (3336 = original size): corner stores chained per component pair, hi copy after the plane-2 sum, `d2 <= r*r` compare (fcompp), light row 1 copied through a float pointer, 640/680 constants/centre stores re-slotted, mesh-> stores direct; remaining: fld operand order in plane sums/first dot, prologue push edi / epilogue pop esi placement, tail chain interleave (centre stores vs 640.m[12]).
// 2026-11-14 round 11: 40 -> 36 insns differ: tail statement order after the cross asm searched by hill climbing (all stores independent, the scheduler only sees ties); 680/640 constants hoisted among the copies. Remaining: fld operand order in the three plane sums and first dot (commutative operand swaps and parens change nothing), prologue push edi / epilogue pop placement, 640.m[12] chain start.
// 2026-11-16 operand-order study (study/FINDINGS.md): plane-1 sum as a z,y,x statement chain 36 -> 34 insns differ; fld-vs-memory operand order of the plane sums / first dot is a VC6 tie-break that no source form moved.
// Prepares the shadow plane for the frame: clip planes from the camera, the light-space matrices and the casters' volume.
// original: FUN_00470940
// 2026-12-05 (rung 10, dead-log pass): DEBUG_LOG("numpolys: %i", g_shadowTriangleCount) before the triangle-count test (1.00 position): no byte changes (3336/388), not kept.
// 2026-12-05 (asm->inline-helper sweep): the light-basis cross block (offset DAT_00509680 operands, immediates in the original) as X87Cross: 3346 bytes, insdiff 78 -> 120 (a helper loads its pointers from stack homes); dropping the leading empty `__asm { }` is byte-identical. Neither kept.
// 2026-12-06 (rung 10, CullSphere lever): not applicable: the only 0xb8..0xc4 accesses are READS of a caster's sphere (o->center/o->radius) and camera->radius, which a typed CullSphere would compile identically; no store group to move. Not tried further.
// 2026-12-09 (rung 1, ~50 compiles): 388 unchanged. Calls 0x4b5540 is only a name (ViewMat::Multiply vs Mat4Local::Multiply, same address). x-term fld order (c.x*N.x, dir.x*fwd->x) is insensitive to operand/sum order, parens, += vs =, Dot() helper, local copies (cx copy 387), Vec3& / pointer aliases, float-array reads; early return, declaration order of fwd/dir (417 worse), 0.5f/ and 1.01f statement order, flag-op spellings: no change.
// 2026-12-13 (iteration 124, rung 3b, ~40 compiles): 388 unchanged. Tried: all 12 term-order/operand-order forms of the plane-0 sum (identical output, canonicalised), float and double accumulator chains for plane 0 (412), const float* row pointer for dir (388), double dt (421), Dot() (404), fwd/dir as camera->forward/LightRow(2) direct (1703/547), const Vec3 refs, up/right declared with fwd (396), operand order of the up/right dot chains, hoisted camera->right pointer (388/433), tail statement swaps of 0x509540/0x509550 and 0x5096d4/d8 (388), DAT_00509500 = *fwd copy (1856), c stores before the 0x509500 stores (410). Left: push edi/pop esi placement, fld operand order in 4 sums, centre-transform arg interleave, tail chain interleave.
// 2026-12-13 (iteration 125, rung 3b, ~60 compiles): 388 unchanged. Tried operand-rank respellings of every x-term base: fwd as Vec3& / camera->forward.x / LightRow(2).x in the first dot, dir via local pointer (404), c as Vec3&/Vec3* (388, reference chain 457/3339), DAT_00509500/10 as Vec3&/Vec3*/n0 pointer for the sum and for the arm stores (388-396, 3339 for refs), plane-0 as float/double chains in x,z,y / z,x,y / y,z,x order (412; (double)c.x first term 396), x-term as c.x*N.x, N.x*c.x, *(&N.x), *(float*)&c, (&c)->x (all 388), Multiply arg via right/local pointer and t14 temp (388), fwd/dir declared at function top (1752 / 395). Orig loads c.x before N.x (local first) and dir.x before fwd->x; ours is the reverse and no base spelling flips it (offset-0 operands tie-break the other way). Left: fld operand order in 4 sums, push edi/pop esi placement, centre-transform arg interleave, tail chain interleave.
// 2026-12-13 (iteration 131, rung 3b, ~330 compiles): 388 unchanged. Lever (n) generator over the four sites (first dot, plane-0/1/2 sums) x 6 term orders x {one expression, `s=a; s+=b`, `s=b+s`} x x-term operand swap / all-term swap: every form gives 388 (best) or worse (389-412); operand swaps are canonicalised away. Also product temps first, double accumulators, `s=c.x*N.x; s+=z; s+=y` and two-term-then-x chains (q*: 390-1729). Left: fld operand order in 4 sums, push edi/pop esi, centre-transform arg interleave, tail chain interleave.
// 2026-12-13 (iteration 143, rung 3b, ~35 compiles): 388 unchanged (insdiff --norm 60 lines). Lever (s): 1..8 initialised dummy int locals at the function top and before each of the three plane sections: 60-64 lines, never fewer, no x87 order flipped. Left: fld operand order in 4 sums, push edi/pop esi, centre-transform arg interleave, tail chain interleave.
// 2026-12-14 (iteration 152, rung 3b, ~45 compiles): 388 unchanged (insdiff --norm 60 lines). Plane-0 sum: orig loads x,z,y terms local-first (ours z,y,x global-first, independent of written order); tried x,z,y chains/float+double accumulators/(a+b)+c, static Dot helpers (x,z,y and z,y,x; both arg orders; pointer form), sum duplicated in both arms (VC6 re-merges: 388), c as ScenePoint (388; init/assign/operator+ forms 390-1753), c via float* view (388), N/c copied into locals (446-449), fwd/up/right/dir hoisted above `flags |= 1` or the ready test to move push edi (1752, size 3333). Left: fld operand order in 4 sums, push edi/pop esi placement, centre-transform arg interleave, tail chain interleave.
// 2026-12-17 (iteration 256, math-level sweep): fabsf at the four fabs sites 404 -> 719 (size 3328), fabsf at the (float)fabs pair 756, at the compare pair 759; not kept.
// 2026-12-18 (iteration 271): the leading empty `__asm { }` statement (byte-identical without it, see the 2026-12-05 line) is gone; previous text: da8e196.
// 2026-12-18 (iteration 271, ~12 compiles, 404 unchanged, raw insdiff 76): (1) the fourth parameter is the lead caster, not a camera: Car::UpdateShadowTarget passes `target` = v->body / v->caster (src/unk_469630.cpp), and it is handed on to RenderToTexture / RasteriseSoftware as their ModelObject* lead. Prototype (header include/unk_46fdf0.h edited in a scratch run, then restored: not this agent's file): `ModelObject* lead` with a file-local `WorldRow(node, row)` accessor (the shape of Camera::Right / Up / Forward) for the three world rows, `lead->world` for the 0x5095c0 copy, X87Xform and Multiply, and RenderToTexture(lead) / RasteriseSoftware(lead) without the `(ModelObject*)camera` cast: byte-identical (404, raw 76); lead for the header owner. (2) push edi / pop esi: the register usage is identical to the original's (same esi / edi lines), only the save nesting differs (original edi outer, pushed before the ready `je`, esi inner, popped after the roots loop; ours esi outer, both after the `je`), and that one-byte shift is most of the 404. Not moved by `if (!ready) return;` (identical) or whole-Vec3 `c = camera->position;` in the six arms (406, raw 80, push placement unchanged), nor by one function-scope `int i` shared by the casters, corners and roots loops (the BuildColourLuts shape; `int i;` or `int i = 0;` with the casters loop continuing from it: identical, VC6 splits the webs).
// 2026-12-19 (iteration 272): the fourth parameter is the lead caster `ModelObject* lead` (was `Camera* camera`): Car::DrawCar passes the car body
// or its caster copy and the body hands it on to RenderToTexture / RasteriseSoftware (no `(ModelObject*)camera` cast left). Its rows are read
// through WorldRow (the shape of Camera::Right / Up / Forward), its world matrix as lead->world; the retyped signature and body (every
// `camera->` line) are in the previous text: 3ac94a9.
// 2026-12-20 (iteration 278, ~45 compiles): kept, 404 -> 199 differing (3336 B), raw insdiff 76 -> 98, and seven float sums now computed
// in the original's association. (1) The edi / esi save nesting: the tail is `if (g_shadowTriangleCount == 0) return;` instead of an
// `if (g_shadowTriangleCount != 0) { ... }` block. The early return reaches the function exit, so VC6 saves edi (used up to the end) in the
// entry block before the ready test and restores esi (used up to the roots loop) right after the loop, as the original: 404 -> 115, raw 62.
// Found by the shape: the original's !ready branch joins before `pop edi`, i.e. edi's save region is the whole function.
// (2) Behaviour fix: insdiff and match.py mask relocated operands, so sums of globals compare equal whatever their order. Resolving
// the relocations (objdump of the exe and of the object, scratch script) shows the original computes plane 0 (0x50950c) and the six
// translation sums -(t . row) as (x + z) + y, while VC6 re-associated our unparenthesised `x + z + y` chains to (z + y) + x (a
// different rounding). Explicit parentheses `(a + b) + c` keep the written association (VC6 respects them); only the operand order
// inside the first pair is left (z first, original x first: value-identical). Cost in bytes (scheduling of the tail and of the corners
// init): 115 -> 197. (3) Tail rewritten row by row with the zero column chained `m[3] = m[7] = m[11] = 0` (stores m[11], m[7], m[3] as
// the original does in both blocks): every integer store of the tail is now in the original's order; 197 -> 199 bytes, but resolved
// listing diff 209 -> 167 lines. The asm's own store order as source order: 227. Not kept: the translation sums through a statement
// chain (`float s0 = x; s0 += z; s0 += y;`: x first as the original, one-use temp), a RowDot(const Vec3&, const float*) helper
// (identical / raw 108), `y + (x + z)` / `(z + x) + y` (same as the kept form), an early return after RenderToTexture (3356 B).
// Left: the first-pair operand order in the sums, the fstp placement of the three tail sums (each one or two stores early), the
// Multiply argument interleave and the corners init schedule (moved by the block-1 parentheses), the sprite colour fstp placement.
// 2026-12-20 (iteration 281, 1 compile): the lead's rows as `&lead->world.Row(n)` (were `&WorldRow(lead, n)`, the retired file-local
// helper above) and the light matrix's up row as `DAT_00509680.Row(1) = -DAT_00509560;` (was `*(Vec3*)&DAT_00509680.m[4] = ...`;
// previous text: commit 6c4453f): bytes identical (3336 / 199).
// 2026-12-21 (iteration 284, ~7 compiles, 199 unchanged, raw 98): ehcheck: frame and EH states equal the original's (no hint);
// x87check --sym --resolve --locals 0 differing events. The left hunks are relocation-masked operand-order ties (the x terms of the
// first dot and the plane sums: the original loads the local / row operand first, ours the global; the tail translation sums: the
// original's x pair centre-first and z / y terms row-first, ours centre-first throughout) and their schedule fallout (Multiply
// argument interleave, tail fstp placement). The RasteriseObject levers of this iteration (accumulator chains in the original's load
// order, name-keyed slot ties) do not apply: the frame already matches and the tied sums are already the original's trees. The
// operand-order ties are not name-keyed: c renamed p / pos / centre / origin / anchor / q gives identical bytes (199, raw 98).
// 2026-12-22 (iteration 307): the six dot products through one helper (they had five different spellings); 288 helper forms compiled, 124 -> 120 insdiff lines.
// Traced: with both operands in memory the load order is the operand sort alone, by base symbol number; the first test needs dir's key above
// fwd's, the other two up's and right's above dir's. No declaration order of c / dir / fwd / up / right does that. Previous lines: commit 4c674075.
// 2026-12-22 (iteration 312): the light rows and lead->position are copied as whole vectors (were x / y / z stores): 3336 B, 199
// differing unchanged, raw insdiff 98 -> 96. Previous lines: commit 8b843699.
// 2026-12-23 (iteration 317): 199 -> 167 differing (3336 B), x87check 1 -> 0 differing events. Behaviour fix: since iteration 307 plane 0
// (0x50950c) went through DotFromZ, i.e. (z + y) + x, against the original's (x + z) + y. Plane 0 and both sets of translation sums
// now go through DotXZY. Not kept (lead): DotXZY for plane 0 and the first translation only, the second written out as before: 144
// differing. 1..32 dummy locals and helper body / argument orders do not lower it further. Left: the load order of the first dot, the
// plane-1 z term and the tail sums, and the schedule of the tail.
// 2026-12-23 (iteration 320): 167 / 3336 B, raw insdiff -/+ 42 / 42, unchanged. The 144 lead was rejected: the resolved original sums
// both sets of translations as (x + z) + y with the same loads, so nothing in it tells the second set apart from the first. Tried,
// all worse: casters[i] without `p`, no `r` / `dir` / `r1` / `fwd` local, DotFromZ(d, d) for the length, d through operator-=. No `n`
// local: identical bytes (not changed).
// 2026-12-23 (iteration 326): unchanged, 167 / 3336 B, raw insdiff 84. Tried on the tail: SetInverseOf for the written-out copies (a call,
// 3218 B, 401), Row(3) as the sums' second argument or as the centre's target, the DotXZY arguments swapped (167 each), the sums before the
// matrix copies (166, raw 84: the same hunks, not kept), m[15] before the sums (172).
// 2026-12-23 (iteration 327, about 56 variants, nothing kept): 167 differing, unchanged. Traced (operand keys, scheduler windows): the
// differences are operand orders, the rest follows from them. (1) Light tests, x: the number of `dir` mod 8 has to be above `fwd`'s and
// below `up`'s and `right`'s (now 9, 10, 15, 20); third test, z: one more shared expression between the second and third test. (2) Plane 1,
// z: 2 or 3 more global symbols numbered before DAT_00509518 (now 638, c.z 1064). (3) Matrix sums: the 81-entry window that starts at
// 0x470d24 holds one entry fewer in the original, the x87 copy of a parenthesised pair. Inferred, not proved: the sums are the plain
// unparenthesised Dot() and VC6 orders the terms x, z, y by their product keys. With today's numbers Dot() everywhere gives z, y, x (140
// differing, but other rounding), so it is not kept.
// 2026-12-23 (iteration 329, about 75 variants, over the limit of 60; source unchanged, 167 differing). Traced: the first set calls
// SetInverseOf (0x472c90), the tail has it expanded with the zeros forwarded. One helper used at both places, `SetInverse(out, m)` =
// `out.SetInverseOf(m)` plus the three translation sums, gives exactly that when SetInverseOf is an inline member: the first site's budget
// share refuses it (cost 274), the second one's expands it. With whole-Vec3 rows and the caster loop reading the sphere centre through a
// reference, all operand orders and the association of both sets of sums are the original's (161 differing / 3336 B, resolved listing
// 114 -> 92 lines). Lead: analysis/leads/prepare_329_setinverse.patch; not kept, it needs SetInverseOf inline in include/scene_object.h
// and Vec3 rows in the matrix (raw casts in the patch). RasteriseObject then grows to 1539 B and has to refuse the call.
// Left on that form: (1) light tests: numbers of dir / right; (2) plane 0, y / z: with g_shadowPlanes[] as the only name at least 3 fewer
// globals numbered before it, with three separate objects 4 or 5 fewer; (3) the scheduler window of both sets of sums.
// 2026-12-23 (iteration 330): code unchanged (167). Lead: analysis/leads/prepare_330_17bytes.patch, 17 differing / 3336 B, 0 of 54 float events
// differ: one SetInverse(out, m) for Prepare's two inverses and RasteriseObject's (exact there; g_origin 0x5095b0 is row 3 of DAT_00509580), the
// sums as one unparenthesised z + y + x helper (__forceinline) that VC6 regroups to (x + z) + y here and (z + y) + x there, SetInverseOf inline.
// Not kept: it needs raw casts, `*(Vec3*)&m[i * 4] = ...` for the first four row copies. With Row(i) or constant-row accessors (Right() ..
// Position(), measured) the same sums come out as (z + y) + x, five real rounding differences that the masked listing hides.
// So the original's matrix probably has direct Vec3 row members (not tested; every user of SceneTransform::m[] is concerned).
// Left on the lead: operand orders only, light test 1 x, light test 3 z, plane 0 z and y.
// 2026-12-23 (iteration 331): 167 -> 15 differing (3336 B), x87check 0 of 54. The lead of iteration 330 on typed rows: DAT_00509680.right / up /
// forward / position (MatrixRow members of SceneTransform). Traced: a row named as a member is numbered with Prepare's own symbols (m[12]: 539),
// the same row through any inline accessor (Row(i), a SetRow helper) only after them (1210), and that number decides the sum's grouping. So no
// accessor can replace the member. Plane 0, z / y: fewer globals have to be named before it (computed: 4 or 5 fewer). SetAffineColumn for both last
// columns and DAT_00509570 as a whole vector together give the original's order; either one alone changes nothing. The three axes and dir are const
// references (same bytes as the pointers, no ScenePoint casts). Previous lines: commit 76852f8d.
// Left, operand order only: (1) light test 1, x: the original loads dir first. dir's symbol number mod 8 has to be above fwd's and below up's and
// right's while fwd is numbered after dir: exactly 6 more symbols between dir (9) and fwd (10); confirmed with 6 dummy locals. Vectors declared
// there do it, but the original's unwind states exclude them. (2) light test 3, z: one more shared expression between up->z (1334) and right->z
// (1419), none before. Tried in grids: 280 forms of the three sections, 80 of one
// helper for them (far worse), 72 without the locals: none meets both.
void ParallelShadow::Prepare(RenderDevice* device, void* unused, DrawContext* context, ModelObject* lead, int unused2)
{
    flags |= 1;
    if (ready) {
        g_shadowVertexOut = (ShadowVertex*)mesh->vertices;
        g_shadowIndexOut = mesh->indices;
        g_shadowVertexBase = 0;
        g_shadowVertexCount = 0;
        g_shadowTriangleCount = 0;
        Vec3 c;
        const Vec3& dir = LightRow(2);
        const Vec3& fwd = lead->world.Row(2);
        // Keep the source products in the target's observed z/y/x accumulator order.
        float dt = DotFromZ(fwd, dir);
        if (dt <= 0.0f) {
            DAT_00509500 = fwd;
            c = lead->position;
            c += fwd * (lead->boundsA.b.z + 0.01f);
        } else {
            DAT_00509500 = -fwd;
            c = lead->position;
            c += fwd * (lead->boundsA.a.z - 0.01f);
        }
        // 2026-12-20 (iteration 278): explicit parentheses keep the original's association (c.x * n.x + c.z * n.z) + c.y * n.y; written
        // without them VC6 re-associates the chain to (z + y) + x (a different rounding; match.py and insdiff mask the global operands, so
        // only the resolved listing shows it). The same holds for the six translation sums below and two sums in ProjectMeshes. Old line:
#if 0
        DAT_0050950c = c.x * DAT_00509500.x + c.z * DAT_00509500.z + c.y * DAT_00509500.y;
#endif
        // 2026-12-23 (iteration 317): plane 0 and the translation sums through DotXZY (199 -> 167 differing) (previous lines: commit ee7ce195).
        DAT_0050950c = DotXZY(DAT_00509500, c);

        const Vec3& up = lead->world.Row(1);
        float ut = DotFromZ(up, dir);
        if (ut <= 0.0f) {
            DAT_00509510 = up;
            c = lead->position;
            c += up * (lead->boundsA.b.y + 0.01f);
        } else {
            DAT_00509510 = -up;
            c = lead->position;
            c += up * (lead->boundsA.a.y - 0.01f);
        }
        DAT_0050951c = DotFromZ(DAT_00509510, c);

        const Vec3& right = lead->world.Row(0);
        float rt = DotFromZ(right, dir);
        if (rt <= 0.0f) {
            DAT_00509520 = right;
            c = lead->position;
            c += right * (lead->boundsA.b.x + 0.01f);
        } else {
            DAT_00509520 = -right;
            c = lead->position;
            c += right * (lead->boundsA.a.x - 0.01f);
        }
        DAT_0050952c = DotFromZ(DAT_00509520, c);
        Vec3 lo = lead->boundsA.a;
        Vec3 hi = lead->boundsA.b;

        float low = 1000.0f;
        for (int i = 0; i < 4; i++) {
            ModelObject* p = casters[i];
            if (p && p->position.y < low)
                low = p->position.y;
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
        X87Xform(&g_shadowSphere.centre.x, &half.x, lead->world.m);
        DAT_005095c0 = lead->world;
        DAT_00509680.right = LightRow(0);
        DAT_00509680.up = LightRow(1);
        DAT_00509680.forward = LightRow(2);
        DAT_00509680.position = g_shadowSphere.centre;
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
        SetAffineColumn(DAT_00509680);
        SetInverse(DAT_00509640, DAT_00509680);
        DAT_00509600.Multiply(&lead->world, &DAT_00509640);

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
            X87Xform(&t.x, &corners[j].x, DAT_00509600.m);
            if (fabs(t.x) > maxX)
                maxX = (float)fabs(t.x);
            if (fabs(t.y) > maxY)
                maxY = (float)fabs(t.y);
        }
        DAT_005096e0 = maxX * 1.01f;
        g_shadowSphere.radius = lead->boundsA.d;
        DAT_00509570 = LightRow(0);
        DAT_005096dc = maxY * 1.01f;
        DAT_005096d8 = 0.5f / DAT_005096e0;
        DAT_005096d4 = 0.5f / DAT_005096dc;
        DAT_00509560 = -LightRow(1);
        DAT_00509550 = DAT_00509570 * DAT_005096d8;
        DAT_00509540 = DAT_00509560 * DAT_005096d4;

        // 2026-12-18 (iteration 266): the context's scene roots (were `views`, ViewManager*). Old lines:
#if 0
        int n = context->views.m_count;
        for (int v = 0; v < n; v++) {
            ModelObject* o = (ModelObject*)context->views.m_data[v];
#endif
        int n = context->roots.m_count;
        for (int v = 0; v < n; v++) {
            ModelObject* o = (ModelObject*)context->roots.m_data[v];
            if (o->IsCurrent() && o->type == 1 && (o->flags & 4) && o->triangleCache != 0) {
                const Vec3& centre = g_shadowSphere.centre;
                Vec3 d; d.x = centre.x - o->boundsA.c.x; d.y = centre.y - o->boundsA.c.y; d.z = centre.z - o->boundsA.c.z;
                float r = g_shadowSphere.radius + o->boundsA.d;
                // 2026-12-23 (iteration 320): the same z, y, x dot helper as the other six (identical bytes; previous lines, chained: commit
                // ec81b350).
                float dist = DotFromZ(d, dir);
                if (dist >= -r) {
                    d -= dist * dir;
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
        mesh->primitiveCount = g_shadowTriangleCount;
        DAT_00509680.right = DAT_00509570;
        DAT_00509680.up = -DAT_00509560;
        __asm {
            mov ecx, offset DAT_00509680
            mov edx, offset DAT_00509680 + 0x10
            mov eax, offset DAT_00509680 + 0x20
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
            DAT_00509640.m[12] = -(g_shadowSphere.centre.x * DAT_00509680.m[0] + g_shadowSphere.centre.z * DAT_00509680.m[2] + g_shadowSphere.centre.y * DAT_00509680.m[1]);
            DAT_00509680.m[11] = 0.0f;
            DAT_00509680.m[15] = 1.0f;
            DAT_00509680.m[12] = g_shadowSphere.centre.x;
            DAT_00509640.m[1] = DAT_00509680.m[4];
            DAT_00509680.m[14] = g_shadowSphere.centre.z;
            DAT_00509680.m[13] = g_shadowSphere.centre.y;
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
            DAT_00509640.m[13] = -(g_shadowSphere.centre.x * DAT_00509680.m[4] + g_shadowSphere.centre.z * DAT_00509680.m[6] + g_shadowSphere.centre.y * DAT_00509680.m[5]);
            DAT_00509640.m[14] = -(g_shadowSphere.centre.x * DAT_00509680.m[8] + g_shadowSphere.centre.z * DAT_00509680.m[10] + g_shadowSphere.centre.y * DAT_00509680.m[9]);
            DAT_00509640.m[11] = 0.0f;
            DAT_00509640.m[15] = 1.0f;
#endif
        SetAffineColumn(DAT_00509680);
        DAT_00509680.position = g_shadowSphere.centre;
        SetInverse(DAT_00509640, DAT_00509680);
        *(Quad4*)spriteB.unk60 = *(Quad4*)&DAT_00561af8;
        spriteB.unk60[0] *= 0.9f;
        spriteB.unk40[0] = 0.0f;
        spriteB.unk40[1] = 0.0f;
        spriteB.unk40[2] = 0.0f;
        spriteB.unk40[3] = 0.0f;
        spriteB.unk60[1] *= 0.9f;
        spriteB.unk98 = 0xf;
        spriteB.unk9c = 2;
        spriteB.unk70[0] = 0.0f;
        spriteB.unk70[1] = 0.0f;
        spriteB.unk70[2] = 0.0f;
        spriteB.unk70[3] = 0.0f;
        spriteB.unk20 = 3;
        spriteB.unk60[2] *= 0.9f;
        spriteB.unk24 = 1;
        spriteB.unk60[3] *= 0.9f;
        if (DAT_005012e4)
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
    ShadowSurface* s = ((ShadowTexture*)sysTexture)->Lock();
    surface = s;
    if (!s) {
        return;
    }
    memset(s->bits, 0xff, s->pitch * s->width);
    unsigned r = FloatToInt(spriteB.unk60[0] * 255.0f);
    unsigned g = FloatToInt(spriteB.unk60[1] * 255.0f);
    unsigned b = FloatToInt(spriteB.unk60[2] * 255.0f);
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
    ((ShadowTexture*)sysTexture)->Unlock();
    ((ShadowTexture*)spriteA.texture)->CopyFrom((ShadowTexture*)sysTexture, 0, 0);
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
    SHADOW_DEVICE->GetViewport(&vx, &vy, &vw, &vh);
    SceneTransform proj;
    memset(&proj, 0, sizeof(proj));
    proj.m[0] = 1.0f / DAT_005096e0;
    proj.m[5] = 1.0f / DAT_005096dc;
    proj.m[10] = 1.0f / 99.0f;
    proj.m[14] = -1.0f / 99.0f;
    proj.m[15] = 1.0f;
    DAT_005096b0 -= 10.0f * DAT_005096a0;
    SHADOW_DEVICE->SetRenderState(1, 2);
    SHADOW_DEVICE->Slot37();
    SHADOW_DEVICE->Slot38(0);
    SHADOW_DEVICE->Slot29();
    SHADOW_DEVICE->SetRenderTarget(spriteA.texture, 0, 0, 0);
    ShadowColor white(1.0f, 1.0f, 1.0f, 1.0f);
    SHADOW_DEVICE->Clear(white);
    if (SHADOW_DEVICE->BeginScene()) {
        SHADOW_DEVICE->SetRenderState(5, 0);
        SHADOW_DEVICE->Slot42(8);
        SHADOW_DEVICE->Slot24(1);
        SHADOW_DEVICE->SetWorldMatrix(DAT_005095c0.m, 0);
        SHADOW_DEVICE->SetViewMatrix(DAT_00509680.m, 0);
        SHADOW_DEVICE->SetOrtho(proj.m, 1.0f, 1.0f, 100.0f, 1);
        SHADOW_DEVICE->SetMaterial(&spriteB);
        DrawCaster(lead);
        for (int i = 0; i < 4; i++) {
            if (casters[i]) {
                DrawCaster(casters[i]);
            }
        }
        SHADOW_DEVICE->EndScene();
    }
    SHADOW_DEVICE->Slot30();
    SHADOW_DEVICE->SetViewport(vx, vy, vw, vh);
    SHADOW_DEVICE->SetRenderState(5, 1);
    SHADOW_DEVICE->Slot42(4);
}


// Adds a caster vertex to the output mesh unless its remap slot already holds an index.
// 2026-12-23 (iteration 330): one exit, __forceinline (plain inline: the budget refuses calls inside it). Previous lines: commit 0acd26a1.
__forceinline WORD EmitVertex(WORD vi, SceneVertex* src)
{
    WORD n = g_shadowRemap[vi];
    if (n == 0xffff) {
        WORD index = g_shadowRemap[vi] = (WORD)g_shadowVertexBase;
        g_shadowVertexOut->x = src->position.x;
        g_shadowVertexOut->y = src->position.y;
        g_shadowVertexOut->z = src->position.z;
        *(Vec3*)g_shadowVertexOut += src->normal * 0.005f;
        Vec3 dd(src->position);
        dd -= g_shadowSphere.centre;
        g_shadowVertexOut->colour[2] = g_shadowLutR[src->red];
        g_shadowVertexOut->colour[1] = g_shadowLutG[src->green];
        g_shadowVertexOut->colour[0] = g_shadowLutB[src->blue];
        g_shadowVertexOut->colour[3] = 0;
        g_shadowVertexOut->u = dd.x * g_shadowAxes.ux + dd.y * g_shadowAxes.uy + dd.z * g_shadowAxes.uz + 0.5f;
        g_shadowVertexOut->v = dd.x * g_shadowAxes.vx + dd.y * g_shadowAxes.vy + dd.z * g_shadowAxes.vz + 0.5f;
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
    return p.x * plane.nx + p.y * plane.ny + p.z * plane.nz - plane.d;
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
        if (mesh->material->kind1c != 1) {
            continue;
        }
        TriangleRecord* f = table->records[i];
        unsigned nv = mesh->count;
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
            const ShadowSphere& sphere = g_shadowSphere;
            const ShadowPlane* planes = g_shadowPlanes;
            const Vec3& light = LightRow(2);
            float dn = (face.normal[2] * light.z + face.normal[1] * light.y) + face.normal[0] * light.x;
            if (!(*(unsigned*)&dn & 0x80000000)) {
                continue;
            }
            float faceRadius = face.circle.radius;
            const Vec3& center = face.circle.center;
            Vec3 o;
            o.x = sphere.centre.x - center.x;
            o.y = sphere.centre.y - center.y;
            o.z = sphere.centre.z - center.z;
            float s = sphere.radius + faceRadius;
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
                if ((v0->position.x * planes[k].nx + v0->position.y * planes[k].ny) + v0->position.z * planes[k].nz - planes[k].d > 0.0f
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
    DAT_00509600.Multiply(&obj->world, &DAT_00509640);
    // 2026-12-23 (iteration 331): g_origin 0x5095b0 is row 3 of DAT_00509580, so SetInverse writes it (previous lines: commit 76852f8d).
    SetInverse(DAT_00509580, DAT_00509600);
    ShadowSurface* surf = surface;
    int half = surf->size >> 1;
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
    float a = t / DAT_005096e0;
    float b = t / DAT_005096dc;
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
    DAT_00509600.m[0] *= a;
    DAT_00509600.m[4] *= a;
    DAT_00509600.m[8] *= a;
    DAT_00509600.m[12] *= a;
    DAT_00509600.m[1] *= b;
    DAT_00509600.m[5] *= b;
    DAT_00509600.m[9] *= b;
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
    DAT_00509600.m[13] = -(b * DAT_00509600.m[13]);
    DAT_00509600.m[12] += h;
    DAT_00509600.m[13] += h;
    float* m = DAT_00509600.m;
    MeshNode* node = obj->meshes.At(0);
    g_scanline = surf->bits;
    g_pitch = surf->pitch;
    for (unsigned i = 0; i < node->chunks.size(); i++) {
        MeshChunk* mesh = node->chunks[i];
        SceneVertex* verts = mesh->vertices;
        for (int k = 0; k < mesh->count; k++) {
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
            float ly = g_lightDir.y, lz = g_lightDir.z; float d = cross.x * g_lightDir.x + lz * cross.z + ly * cross.y;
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
                                row[x] = (WORD)*(int*)&g_fillColor16;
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
    SHADOW_DEVICE->SetWorldMatrix(caster->world.m, 1);
    MeshNode* node = caster->meshes.At(0);
    for (unsigned i = 0; i < node->chunks.size(); i++) {
        MeshChunk* m = node->chunks[i];
        int saved = m->lightState;
        m->lightState = 0;
        SHADOW_DEVICE->DrawMesh(m);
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
