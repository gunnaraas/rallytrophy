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
        Vec3& dir = LightRow(2);
        Vec3* fwd = &lead->world.Row(2);
        // Keep the source products in the target's observed z/y/x accumulator order.
        float dt = fwd->z * dir.z;
        dt = fwd->y * dir.y + dt;
        dt = dir.x * fwd->x + dt;
        if (dt <= 0.0f) {
            DAT_00509500.x = fwd->x;
            DAT_00509500.y = fwd->y;
            DAT_00509500.z = fwd->z;
            c.x = lead->position.x;
            c.y = lead->position.y;
            c.z = lead->position.z;
            c += *(ScenePoint*)fwd * (lead->boundsA.b.z + 0.01f);
        } else {
            DAT_00509500 = -*fwd;
            c.x = lead->position.x;
            c.y = lead->position.y;
            c.z = lead->position.z;
            c += *(ScenePoint*)fwd * (lead->boundsA.a.z - 0.01f);
        }
        // 2026-12-20 (iteration 278): explicit parentheses keep the original's association (c.x * n.x + c.z * n.z) + c.y * n.y; written
        // without them VC6 re-associates the chain to (z + y) + x (a different rounding; match.py and insdiff mask the global operands, so
        // only the resolved listing shows it). The same holds for the six translation sums below and two sums in ProjectMeshes. Old line:
#if 0
        DAT_0050950c = c.x * DAT_00509500.x + c.z * DAT_00509500.z + c.y * DAT_00509500.y;
#endif
        DAT_0050950c = (c.x * DAT_00509500.x + c.z * DAT_00509500.z) + c.y * DAT_00509500.y;

        Vec3* up = &lead->world.Row(1);
        float ut = up->z * dir.z;
        ut = up->y * dir.y + ut;
        ut = up->x * dir.x + ut;
        if (ut <= 0.0f) {
            DAT_00509510.x = up->x;
            DAT_00509510.y = up->y;
            DAT_00509510.z = up->z;
            c.x = lead->position.x;
            c.y = lead->position.y;
            c.z = lead->position.z;
            c += *(ScenePoint*)up * (lead->boundsA.b.y + 0.01f);
        } else {
            DAT_00509510 = -*up;
            c.x = lead->position.x;
            c.y = lead->position.y;
            c.z = lead->position.z;
            c += *(ScenePoint*)up * (lead->boundsA.a.y - 0.01f);
        }
        float s1 = c.z * DAT_00509510.z;
        s1 += c.y * DAT_00509510.y;
        s1 += c.x * DAT_00509510.x;
        DAT_0050951c = s1;

        Vec3* right = &lead->world.Row(0);
        float dz = dir.z; float rt = dz * right->z;
        rt = right->y * dir.y + rt;
        rt = right->x * dir.x + rt;
        if (rt <= 0.0f) {
            DAT_00509520.x = right->x;
            DAT_00509520.y = right->y;
            DAT_00509520.z = right->z;
            c.x = lead->position.x;
            c.y = lead->position.y;
            c.z = lead->position.z;
            c += *(ScenePoint*)right * (lead->boundsA.b.x + 0.01f);
        } else {
            DAT_00509520 = -*right;
            c.x = lead->position.x;
            c.y = lead->position.y;
            c.z = lead->position.z;
            c += *(ScenePoint*)right * (lead->boundsA.a.x - 0.01f);
        }
        DAT_0050952c = DAT_00509520.z * c.z + DAT_00509520.y * c.y + c.x * DAT_00509520.x;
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
        DAT_00509680.m[0] = lightMatrix.m[0];
        DAT_00509680.m[1] = lightMatrix.m[1];
        DAT_00509680.m[2] = lightMatrix.m[2];
        const float* r1 = &lightMatrix.m[4];
        DAT_00509680.m[4] = r1[0];
        DAT_00509680.m[5] = r1[1];
        DAT_00509680.m[6] = r1[2];
        DAT_00509680.m[8] = lightMatrix.m[8];
        DAT_00509680.m[9] = lightMatrix.m[9];
        DAT_00509680.m[10] = lightMatrix.m[10];
        DAT_00509680.m[12] = g_shadowSphere.centre.x;
        DAT_00509680.m[13] = g_shadowSphere.centre.y;
        DAT_00509680.m[14] = g_shadowSphere.centre.z;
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
        DAT_00509680.m[3] = DAT_00509680.m[7] = DAT_00509680.m[11] = 0.0f;
        DAT_00509680.m[15] = 1.0f;
        DAT_00509640.SetInverseOf(DAT_00509680);
        DAT_00509640.m[12] = -((DAT_00509680.m[12] * DAT_00509680.m[0] + DAT_00509680.m[14] * DAT_00509680.m[2]) + DAT_00509680.m[13] * DAT_00509680.m[1]);
        DAT_00509640.m[13] = -((DAT_00509680.m[12] * DAT_00509680.m[4] + DAT_00509680.m[14] * DAT_00509680.m[6]) + DAT_00509680.m[13] * DAT_00509680.m[5]);
        DAT_00509640.m[14] = -((DAT_00509680.m[12] * DAT_00509680.m[8] + DAT_00509680.m[14] * DAT_00509680.m[10]) + DAT_00509680.m[13] * DAT_00509680.m[9]);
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
        DAT_00509570.x = lightMatrix.m[0];
        DAT_00509570.y = lightMatrix.m[1];
        DAT_00509570.z = lightMatrix.m[2];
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
                Vec3 d; d.x = g_shadowSphere.centre.x - o->boundsA.c.x; d.y = g_shadowSphere.centre.y - o->boundsA.c.y; d.z = g_shadowSphere.centre.z - o->boundsA.c.z;
                float r = g_shadowSphere.radius + o->boundsA.d;
                float dist = d.z * dir.z; // chained: the original sums z, y, x in that association
                dist = d.y * dir.y + dist;
                dist = d.x * dir.x + dist;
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
        DAT_00509680.m[0] = DAT_00509570.x;
        DAT_00509680.m[1] = DAT_00509570.y;
        DAT_00509680.m[2] = DAT_00509570.z;
        DAT_00509680.Row(1) = -DAT_00509560;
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
        DAT_00509680.m[3] = DAT_00509680.m[7] = DAT_00509680.m[11] = 0.0f;
        DAT_00509680.m[12] = g_shadowSphere.centre.x;
        DAT_00509680.m[13] = g_shadowSphere.centre.y;
        DAT_00509680.m[14] = g_shadowSphere.centre.z;
        DAT_00509680.m[15] = 1.0f;
        DAT_00509640.m[0] = DAT_00509680.m[0];
        DAT_00509640.m[1] = DAT_00509680.m[4];
        DAT_00509640.m[2] = DAT_00509680.m[8];
        DAT_00509640.m[3] = 0.0f;
        DAT_00509640.m[4] = DAT_00509680.m[1];
        DAT_00509640.m[5] = DAT_00509680.m[5];
        DAT_00509640.m[6] = DAT_00509680.m[9];
        DAT_00509640.m[7] = 0.0f;
        DAT_00509640.m[8] = DAT_00509680.m[2];
        DAT_00509640.m[9] = DAT_00509680.m[6];
        DAT_00509640.m[10] = DAT_00509680.m[10];
        DAT_00509640.m[11] = 0.0f;
        DAT_00509640.m[12] = -((g_shadowSphere.centre.x * DAT_00509680.m[0] + g_shadowSphere.centre.z * DAT_00509680.m[2]) + g_shadowSphere.centre.y * DAT_00509680.m[1]);
        DAT_00509640.m[13] = -((g_shadowSphere.centre.x * DAT_00509680.m[4] + g_shadowSphere.centre.z * DAT_00509680.m[6]) + g_shadowSphere.centre.y * DAT_00509680.m[5]);
        DAT_00509640.m[14] = -((g_shadowSphere.centre.x * DAT_00509680.m[8] + g_shadowSphere.centre.z * DAT_00509680.m[10]) + g_shadowSphere.centre.y * DAT_00509680.m[9]);
        DAT_00509640.m[15] = 1.0f;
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
inline WORD EmitVertex(WORD vi, SceneVertex* src)
{
    WORD* slot = &g_shadowRemap[vi];
    WORD n = *slot;
    if (n == 0xffff) {
        n = (WORD)g_shadowVertexBase;
        *slot = n;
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
        float q = dd.z * g_shadowAxes.uz;
        q = dd.y * g_shadowAxes.uy + q;
        q = dd.x * g_shadowAxes.ux + q;
        g_shadowVertexOut->u = q + 0.5f;
        q = dd.z * g_shadowAxes.vz;
        q = dd.y * g_shadowAxes.vy + q;
        q = dd.x * g_shadowAxes.vx + q;
        g_shadowVertexOut->v = q + 0.5f;
        g_shadowVertexCount++;
        g_shadowVertexOut++;
        g_shadowVertexBase++;
    }
    return n;
}

// NONMATCHING: RALLYTROPHY 0x471ab0
// Center offsets now follow the target's z/y/x store schedule; this improves the candidate to 1763/1788 bytes, 1121 diffs.
// The x87 radius and plane schedules are documented by Evidence ev_378c13001f5c265115cca9d40c27f7d342ab1bd4c7ce252692de74fc458d597c.
// Frame/register scheduling remains different (target: Evidence above).
// Tried 2026-10-30 night: 249->203 insns differ with a second induction pointer into the face sphere (cp = &f->cx, += 8 floats) and an explicit begin()?end()-begin():0 count; the o.x/y/z store order, countdown loop, per-use idx[k], volatile count/idx and count if/else forms did not help; still differs in register allocation (target keeps i in ebp, obj in edi, count in a stack slot) and the o locals sit 4 bytes lower than the target's.
// Re-pass 2026-11-01: 203->201 insns by anchoring the face cursor at &f->cz (target: ebp = f+0x18, centre at cp[-2..0], radius cp[1]); 16 variants (volatile f/cp/count, store orders, decl orders, f re-derived from cp) did not help; f/i/j/count live in stack slots in the target while ours keeps them in regs.
// Pass 2026-11-13: 250 -> 186 insns differ (1782 -> 1770 bytes): ScenePoint operator* in EmitVertex (calls now match), component-wise position copy, count as explicit if/else, i1/i2 re-read from idx, plane-0 sum as one expression; remaining: loop-head spills (target keeps i/count/f in stack slots, obj in edi), slot lea CSE in the inlined EmitVertex, vertexBase load before the branch, tail counter schedule.
// 2026-12-06 (rung 10, CullSphere lever): not applicable: the original touches no 0xb8..0xcc field of `this` or the caster (its spheres are per-face records); not tried.
// original: FUN_00471ab0 (project the caster meshes into the shadow plane)
// 2026-12-06 (rung 10, ~75 compiles): count via the inline ShadowMeshNodeRaw::Size() (begin ? end-begin : 0) gives the original's `mov [slot],ecx; mov edx,[slot]` this-temp in the loop head (1770 -> 1772 bytes, 1093 -> 1083 diffs); `WORD i0 = idx[0]` with v1/v2/remap indices re-read from idx[1]/idx[2] -> 1773 bytes, 1072 diffs. Not helped: size()/for-init/reeval/ref/int count, 36 i0 declaration/cast combos. Left: original keeps count in a memory temp and does not thread the begin==0 arm (ours does, and keeps obj in ebx/list in edi/i in esi vs original edi/esi/ebp); EmitVertex blocks 3x ordering (-299/+298 byte moved blocks); plane-sum operand order for v1/v2 (original `fld [pl.ny-4]*v->x` first).
// 2026-12-06 merge review: NOT adopted. The 1072 state needs `((ShadowMeshNodeRaw*)node)->Size()` (a cast of the typed node to the hand raw view; begin ? end-begin : 0); without that cast the WORD i0 / idx[k] form alone is 1122, worse than 1093. Lead: the original's count helper is the `begin ? end - begin : 0` ternary, not std::vector::size().
// 2026-12-09 (rung 2, ~90 compiles): size 1770 -> 1788 (= original), insdiff --norm 279 -> 227, 1093 -> 1071 differing. `for (i = 0; ...)` (the dead i = 0 store makes the At() argument a literal and gives the original's join before the loop test: count in a slot, no threaded begin==0 exit) + `WORD i0 = idx[0]` with v1/v2/remap slots read from idx[1]/idx[2] + count through the raw node view (as the 2026-12-06 note). Header ShadowMeshNode swaps (own vector class with size()/operator[]/MeshCount) and typed size()/MeshCount() all gave 1797-1811 bytes; count helpers (inline/forceinline/ref/out-param), reversed arms, empty(), raw-all node, literal At(0), z/int zero vars: no gain. Left: register map (original obj edi, list esi, i ebp; ours ebx/edi/esi), the three EmitVertex tails (vertex counters: original loads/increments g_shadowVertexCount and Base separately).
// Merge review 2026-12-09: the `((ShadowMeshNodeRaw*)node)->Size()` cast (1788 = size, insdiff 227) stays rejected as a pun of the typed node; merged the typed ternary `count = node->meshes.begin() ? node->meshes.end() - node->meshes.begin() : 0` with `for (i = 0; ...)` and `WORD i0` / idx[1], idx[2] re-reads: 1785 bytes, insdiff 279 -> 234.
// 2026-12-09 (iteration 120, rung 3b, ~120 compiles): 1785 -> 1791 bytes (orig 1788), insdiff --norm 234 -> 201, 1126 -> 1110 differing. Kept (all natural): face indexed `f = &table->faces[i][j]` instead of f++ (1126 -> 1041; the original keeps f in a slot, cp in ebp), `g_shadowVertexCount++` before `g_shadowVertexOut++` in EmitVertex (234 -> 215), EmitVertex takes the WORD vertex index (`and reg,0xffff` before the remap lookup like the original; 215 -> 201). Not helped: volatile Count/Base/Out (header probes: 1768-1955 bytes, 211-543 insdiff), all 48 spellings of the v0 plane sum (VC6 canonicalises; accumulated `q = a; q = b + q;` gives the original x,y,z order but the x/y operand order inside terms stays swapped, 238), cp declared late / for-init comma / cp from f per iteration, f/cp/idx fully indexed, `count : i` / default-i-then-override / separate zero var (push ebp not reproduced), unsigned/int i0, post-increment Base. Left: loop head (original keeps zero in ebp for At(0), the begin test and the i store; ours pushes literals), plane operand order for x/y terms, counter groups (original reloads the second counter after the first store).
// 2026-12-13 (iteration 134, rung 3b, ~40 compiles, nothing kept): original structure read from its listing: i lives in a slot, count in another (the zero register ebp is only the shared constant), inner loop is f += 0x20 / cp += 8 floats / idx += 3 with nf itself counted down (`dec`/jne) and cp = f+0x18 set after the nf test. Tried: `for (; i < count; ...)` without the i = 0 reset (A: zero in a register for At(0)/count slot like the original, 1781 bytes, 1021 diff but insdiff 211 vs 201, so not kept; with `unsigned z = i; At(z)` 203/1022, steered, in scratch/steered_z_A.cpp), f++/cp += 8 with j or nf counted down (nf>0, nf!=0, cp in for-init, nv/nf/cp declaration orders: 1787 bytes, 1092 diff, insdiff 222-232), count else-arm `: i` / if forms, obj->faceTable read in the loop, int types, all 6 EmitVertex counter orders (201-273). Left: original compares begin against the zero register (`cmp ecx,ebp`; ours `test`), register map (original obj edi, list esi, i slot, nf esi, cp ebp), counter groups.
// 2026-12-14 (iteration 145, rung 3b, ~48 compiles): kept (natural): index stores as `g_shadowIndexOut[0..2] = n0..n2; g_shadowIndexOut += 3;` 1791 -> 1787 bytes (orig 1788), 1110 -> 1095 differing, insdiff --norm 201 -> 203 (size/bytes closer, lines flat). Not kept: `for (; i < count; ...)` zero-register form (1781, 1021 diff, 211 lines; i/zero lands in edi and obj in ebx vs original ebp/edi: zero var out-ranks obj), z/At(0)/ml-pointer/table-first/count if-forms and `!begin ? 0 :` / const / int count / `list` pointer for begin (CSE'd back to edi; original keeps begin in a slot): 1777-1791, no gain; n[3] array and inline `*out++ = EmitVertex()` worse (1804). Left: loop-head register map, begin slot, EmitVertex tails.
// 2026-12-14 (iteration 157, rung 3b, ~40 compiles): kept (natural): face cursor `f++` with `cp = &f->cz` set per face (dn then reads nz/ny through cp like the original and nx through f) and a separate `m` mesh index in the for-init: 1787 -> 1788 bytes (= original), 1095 -> 1041 differing, insdiff --norm 203 -> 228 (bytes/size closer, lines worse: head loop shape gains a jmp). Not helped: plane sums as PlaneDistXYZ/ZYX accumulated helpers (inline: not inlined, 1461; forceinline: 1796, 1091-1094), pl/v as references (identical), nf countdown / end-pointer f loops, cp/f declaration positions (1104-1111), `for (; i < count;)` on this form (1150), while-loop index (1123), EmitVertex counter permutations on this form (1022-1150 bytes, 242-310 lines; Out++/Count/Base order 1023/246). Left: loop-head register map, plane x-term operand order, EmitVertex tails.
// 2026-12-14 merge review: NOT kept: f++ reverses iteration 120's evidence-backed indexed f (the original keeps f in a slot), the second mesh index `m` next to `i` is a slot steer, and insdiff rose 203 -> 228 (size 1788 alone does not justify it). The agent's rename also rewrote the 2026-12-09 history line; restored verbatim.
// 2026-12-15 (iteration 226, ~30 compiles): the caster is a ModelObject now (meshes / triangleCache / boundsA), the nodes MeshNode (chunks), the meshes
// MeshChunk (material->kind1c, count, triangleCount), the vertices SceneVertex and the face table MeshTriangleCache::records (TriangleRecord; normal[3],
// circle.center_radius[2] is the old cz). 1787 bytes / 1095 differing -> 1792 / 1059: `cp` initialised from `table->records[i]` before the loop and the
// face pointer `faces` declared right before it (face/cp declared together after the vertex locals: 1141 / 1099; no `faces` local, the loop re-reading
// `table->records[i][j]`: 1138; records as a raw pointer: same, so the vector is not the cause).
// 2026-12-15 (iteration 242, ~5 compiles, nothing kept): original listing order read again: after the kind1c test it loads
// table->records[i] into a slot BEFORE the count / triangleCount loads, then cp = that + 0x18 after the verts load; i lives in ebp
// (homed in a slot, reloaded at the back edge) and that ebp is also the zero for both At(i) calls, the `begin == 0` arm and the first i store.
// Tried: `faces = table->records[i]` right after the kind1c test and `cp = &faces->circle.center_radius[2]` (the original's load
// order; records[i] is then computed once): 1789 bytes, 1111 differing, insdiff 230 (was 1792 / 1059 / 224); plus `for (; i < count;)`:
// 1779 / 1141 / 240 (i/zero to edi, obj to ebx); `for (; i < count;)` alone on the iteration-226 form: 1782 / 1083 / 240.
// 2026-12-16 (iteration 246, ~9 compiles, nothing kept): read the head listing again: the original's first instruction is `xor ebp,ebp` and the same ebp is `push`ed for both At() calls, compared with `cmp ecx,ebp` (not `test`) for begin, stored as count in the empty arm, compared with `cmp [count],ebp` and stored as the i slot; ebp is only a shared zero (cp reuses it later), obj stays edi / list esi. Tried: begin compared against the zero variable (`begin() == (MeshChunk**)i ? i : size`) gives the original's je/jmp arm shape but folds the zero (1788 bytes, 1085 differing, insdiff 222); separate `unsigned z = 0` with At(z), `: z` arm, `!= (MeshChunk**)z`, `i = z` (1792 / 1059 / 218-220: z is constant-propagated, no register); `unsigned z = i` plus `for (; i < count;)` (1782 / 1082 / 236, i in esi, obj ebx); the first At() result bound to an unused node0 (insdiff 218, a one-use temp, not kept). The zero only stays a register when it is the loop's own i (then it out-ranks obj for edi/ebx); no spelling keeps it a separate register-allocated zero while i is homed in a slot.
// 2026-12-18 (iteration 271, ~30 compiles, nothing kept; slot map read from the listing: frame offsets 0 dn/s/n0, 4 idx (shared with n1), 8 o, 0x14 f (records[i], then the f++ cursor), 0x18 count, 0x1c cp, 0x20 verts, 0x24 i, 0x28 nf countdown, 0x2c table, 0x30 d, 0x34 this, 0x38 chunks begin, 0x3c/0x48/0x54 the three EmitVertex dd, 0x60 operator* temp, 0x6c/0x78/0x84 the normal*0.005 temps; ours differs only in 0x04..0x38). Structural evidence found (each reproduces an original instruction shape): (a) `unsigned count = node->chunks.size();` (VC6's `_First == 0 ? 0 : _Last - _First`) gives the original's jne/jmp arm order, the begin reload `mov ecx,[eax+0x34]` after the count test and the begin home reloaded at the loop head (1791 B / 1084 / raw 335 / norm 229 alone); (b) with it, `TriangleRecord* f = table->records[i];` right after the kind1c test, the face loop `for (j...; j++, f++, idx += 3)` and `float* cp = &f->circle.center_radius[2];` per face give the records[i] slot store after the kind1c test, the cp induction pointer set after the nf guard (`lea reg,[f+..]`), nz / ny read through it and nx through the f slot: 1785 / 1106 / raw 314 / norm 204 (baseline 1792 / 1059 / 314 / 222); left on that form: i / nf / cp take esi / ebp / esi where the original has ebp / esi / ebp (every cp access differs in its modrm byte), our IV is anchored at +0x10 (&f->circle) where the original's is +0x18, the zero register, EmitVertex internals. Not kept (bytes). On (a)+(b): `v0 = verts + idx[0]` 1788 (= original size) / 1061 / raw 378 (drops the original's `mov eax,edx; and eax,0xffff` WORD conversion: a coincidence, not the original's shape); EmitVertex(unsigned vi) 1784 / 1064; i0 at mesh scope identical; `for (; i < count;)` 1790 / 1145 (threads the empty arm again); At(0) literals with a for-scoped i 1803 / 1129; nf/nv declaration swap identical; nf counted down (`for (; nf != 0; nf--, ...)`) 1803 / 1128; cp as a second cursor declared before the loop (`cp += 8`) 1782 / 1126; no cp, `f->circle.center_radius[k]` reads 1761 / 1109 (f gets a register). On the baseline: `*g_shadowIndexOut++ = n0..n2` (the original's three `add eax,2` stores) 1796 / 1087, and with (a)+(b) 1807 / 1132; `*slot = n = (WORD)g_shadowVertexBase` identical; `if (*slot == 0xffff) ... return *slot;` 1811 / 1151; __forceinline EmitVertex identical; f++ with cp per face on the begin ternary 1780 / 1119.
// 2026-12-20 (iteration 278, ~4 compiles): kept (behaviour fix), 1792 / 1059 -> 1788 / 1080 (the original's size), raw insdiff 314 -> 324:
// with relocations resolved the original computes dn as (z + y) + x and the v0 plane test as (x + y) + z, as written; VC6 had
// re-associated ours to (x + z) + y and (z + y) + x. Parentheses keep the written association (see Prepare's 2026-12-20 line). The
// v1 / v2 tests and the squared length already matched. dn alone: 1788 / 1082; v0 alone: 1792 / 1064.
void ParallelShadow::ProjectMeshes(ModelObject* obj)
{
    unsigned i = 0;
    obj->meshes.At(i);
    MeshTriangleCache* table = obj->triangleCache;
    MeshNode* node = obj->meshes.At(i);
    unsigned count = node->chunks.begin() ? node->chunks.end() - node->chunks.begin() : 0;
    for (i = 0; i < count; i++) {
        MeshChunk* mesh = node->chunks[i];
        if (mesh->material->kind1c != 1) {
            continue;
        }
        unsigned nv = mesh->count;
        unsigned nf = mesh->triangleCount;
        if (nv > 0x4000) {
            continue;
        }
        memset(g_shadowRemap, 0xff, nv * 2);
        WORD* idx = mesh->indices;
        SceneVertex* verts = mesh->vertices;
        // 2026-12-19 (iteration 274): the circle is the SceneSphere (previous line `float* cp = &table->records[i]->circle.center_radius[2];`: commit 893319e).
        float* cp = &table->records[i]->circle.center.z;
        TriangleRecord* faces = table->records[i];
        for (unsigned j = 0; j < nf; j++, cp += 8, idx += 3) {
            TriangleRecord* f = &faces[j];
            // 2026-12-20 (iteration 278): parentheses keep the original's association (z + y) + x here and (x + y) + z in the v0 plane test
            // below (unparenthesised VC6 re-associated them to (x + z) + y and (z + y) + x). Old lines:
#if 0
            float dn = f->normal[2] * LightRow(2).z + f->normal[1] * LightRow(2).y + f->normal[0] * LightRow(2).x;
                if (pl->nx * v0->position.x + v0->position.y * pl->ny + v0->position.z * pl->nz - pl->d > 0.0f
#endif
            float dn = (f->normal[2] * LightRow(2).z + f->normal[1] * LightRow(2).y) + f->normal[0] * LightRow(2).x;
            if (!(*(unsigned*)&dn & 0x80000000)) {
                continue;
            }
            float faceRadius = cp[1];
            Vec3 o;
            o.x = g_shadowSphere.centre.x - cp[-2];
            o.y = g_shadowSphere.centre.y - cp[-1];
            o.z = g_shadowSphere.centre.z - cp[0];
            float s = g_shadowSphere.radius + faceRadius;
            float d = o.z * LightRow(2).z;
            d = o.y * LightRow(2).y + d;
            d = o.x * LightRow(2).x + d;
            if (d > s) {
                continue;
            }
            o -= d * LightRow(2);
            if (o.x * o.x + o.y * o.y + o.z * o.z > s * s) {
                continue;
            }
            WORD n0, n1, n2;
            WORD i0 = idx[0];
            SceneVertex* v0 = verts + i0;
            SceneVertex* v1 = verts + idx[1];
            SceneVertex* v2 = verts + idx[2];
            for (int k = 0; k < 3; k++) {
                ShadowPlane* pl = &g_shadowPlanes[k];
                if ((pl->nx * v0->position.x + v0->position.y * pl->ny) + v0->position.z * pl->nz - pl->d > 0.0f
                    && v1->position.z * pl->nz + v1->position.y * pl->ny + pl->nx * v1->position.x - pl->d > 0.0f
                    && v2->position.z * pl->nz + v2->position.y * pl->ny + pl->nx * v2->position.x - pl->d > 0.0f) {
                    goto skip;
                }
            }
            n0 = EmitVertex(i0, v0);
            n1 = EmitVertex(idx[1], v1);
            n2 = EmitVertex(idx[2], v2);
            g_shadowIndexOut[0] = n0;
            g_shadowIndexOut[1] = n1;
            g_shadowIndexOut[2] = n2;
            g_shadowIndexOut += 3;
            g_shadowTriangleCount++;
    skip:;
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

// original: FUN_004721b0
// NONMATCHING: RALLYTROPHY 0x4721b0
// 2026-12-03: moving At(0) before/after the m[13] store, m13 as accumulator/double/comma form, verts declared after/before the asm block, volatile read before asm - none better than 41 bytes.
// 2026-11-18 (not kept): reading the vertex count in C++ (`int vc = mesh->vertexCount; if (vc <= 0) goto clear_done;`) with the asm clear loop then relying on vc being left in ecx puts the mesh/verts spills after the count load like the original, and with the p2 sums as statement chains (`qe = m[4]*v2->y; qe = m[0]*v2->x + qe; qe = m[8]*v2->z + qe; x = qe + m[12];`) reaches norm 2 / raw 42 - rejected because the asm block depends on a register the compiler happens to choose. Left in that state: `fadd [h]` one instruction before the At() `lea` (orig after); 13 double/accumulator/comma/local-pointer forms of the m[13] statement did not move it.
// 2026-11-15 reg sweep (27 compiles, none better than 30 insns): mesh takes esi and the k-loop pointer edx (original: mesh edx, pointer esi). Immune to vc/idx/fc hoists, re-evaluation, pointer/while/do loop forms, mesh outside the loop.
// Tried 2026-10-30 night: 159->43 insns differ (1372/1372 bytes): v0/v1/v2 pointers up front, then `Vec3 e1 = *v1; Vec3 e2 = *v2;`
// (copy-constructed, e1 first), non-volatile h with volatile reads at its later uses and ((volatile float*)m)[12] += h.
// Re-pass 2026-11-01: x/y projection sums for v0/v1 as chained temps in asm order (v0 x,y,z; v1 z,y,x) 43->34 insns; d-dot order, e1/e2 hoisted decls, volatile mesh, m12 forms (20+ variants) did not help.
// 2026-11-12: d-dot fixed by loading ly/lz into locals first (34 -> 30 insns, 40 -> 38 bytes); e1/e2 slot swap variants (6 forms) no help.
// 2026-11-16: hand-written x87 clear loop fixes mesh/cursor registers (30 -> 23 insns, 41 bytes at exact size). C++ loop/node reorder variants were worse.
// Remaining: mesh/verts spill after the vertex-count load in the target, and fadd [h] follows the At() argument lea; an asm call-boundary probe was worse.
// 2026-12-04 (rung 10, ~150 compiles): the hand-written asm clear loop replaced by the plain counted C++ loop (41 -> 38 bytes at exact size; spills now sit after the count load like the original). Left: (1) mesh esi / loop pointer edx, original mesh edx / pointer esi; (2) `fadd [h]` one slot before the At() `lea`.
//   Lead for (1): ANY read of `mesh` inside the triangle-loop BODY (probe: `mesh->vertices[idx[0]]` for v0) gives the original's registers in the clear loop, i.e. the original treats mesh as memory-homed like `this`; the probe itself costs a reload, so the real body use is still unknown. No effect: shared function-scope `p`/`j`, pointer/down-counter/while/end-pointer clear loops, an inline ClearProjected(count | mesh), mesh/verts at function scope, verts defined first or re-assigned, `fc` hoist, do-while / for(;;) / nested-if triangle loops.
//   Lead for (2): h is memory-homed in the original (`fst [h]`, two `fadd [h]`). A real use of h after the At() call (probe) gives exactly that x87 sequence with the natural `m[13] = -(b * m[13]); m[12] += h; m[13] += h;` and no volatile, but puts push/lea three and one slots early. No effect (h stays on the x87 stack): const float& / pointer / by-value or by-reference inline Translate helpers, plain struct/array/union homes, variable reuse (b, t), two-step t/a/b, a double temp; a Vec3 member home works but adds an EH state store.
// Projects the back-facing triangles of a caster's meshes into the shadow plane (16.16 fixed point) and
// fills them into the locked shadow surface.
// 2026-12-05 (asm->inline-helper sweep): CROSS() as X87Cross(&cross.x, &e1.x, &e2.x) without ca/cb/cresult: same 38 bytes / 22 insdiff lines (pointer-home stores reordered only); e1/e2 declaration variants worse. Not kept.
// 2026-12-06 (rung 10, CullSphere/inline-member lever): no 0xb8..0xcc access here. `e1 -= *v0` / `e2 -= *v0` through the inline Vec3::operator-= (either, both) and ca/cb declaration swap: byte-identical 38. Left as before: e1/e2 frame slots swapped (original e1 at ebp-0x58, e2 at -0x64), fadd [h] before the At() lea, mesh esi/edx.
// 2026-12-08 (steering cleanup): `((volatile float*)m)[12] += *(volatile float*)&h` replaced by plain `m[12] += h`: 1372/1372, 38 diff -> 1371/1372, 758 diff (m[12] = m[12]*a + h: 1359, 680). The volatile pair bought 720 diff bytes (it keeps h memory-homed, fadd [h]); restore if the rest ever matches.
// 2026-12-08 (cleanup pass 2, 6 compiles): by-value ShiftXY(m, m13s, h) helper (inlined, same 758), m13 add after At(0) (1382, 665), h computed inline from surf->size, m13 accumulator form (757): the x87 stays `fld st(0)` instead of `fst [h]`; no steering-free form keeps h in memory.
// 2026-12-08 (z3, ~36 compiles, none better than 38): e1/e2 slot swap - e2 declared first (any form), cross declared after e1/e2, ca/cb/cresult declaration orders (3), a named struct holding cross/e2/e1, split `Vec3 e;` + assignment, e1 built by the 3-float ctor: all worse (EH states / size shift). fadd [h] after the At() lea - comma in the argument or this expression, m13 store before/after At, a `ShadowMeshList* list` local at three positions, a forceinline ShiftXY helper (two forms), volatile on the m13 read: same 38 or worse. mesh register - faceCount hoisted, indices read before the clear loop, while-loop latch: worse.
// 2026-12-08 (m6, ~6 compiles, no steering kept): m13 store moved after At(0) makes h memory-homed without volatile (call between def and use) but spills m13Scaled across the call and loads m13 late (worse); a real use of h after At (`if (h < 0) return;` after At, at function end, `(int)h` store, `float hh = h` read at the end) either keeps h on the x87 stack (`fld st(0)`, push/lea hoisted above the m12 fld) or moves h's slot; same 758 as the clean source.
// 2026-12-08 (m6 sweep 2, 15 variants via try_variants, none kept): forceinline helper with const float& h (both rows, or one AddOne per row), non-inlined helper (adds a call, 1375), local struct {x,y} off = {h,h}, h inline-fild'd twice (1373), m12/m13 order and += forms, h declared after/between t,a,b (1374/1369, 633-712 diff but wrong size), h via float[1] / const float& / const float* local: all 756-761 diff (the baseline is 758); h stays in a register in every inlined form.
// 2026-12-08 (structure pass, ~90 compiles, insdiff --norm 35 -> 35 lines, 758 diff bytes unchanged, none kept): original EH map is cross -0x70 (state 0), first-built e -0x58 (state 1), second -0x64 (state 2), i.e. later-declared sits lower than earlier unlike ours; tried cross at mesh/function scope (605/1365 and 797/1368 bytes but 62/53 insns), e2 in an inner block (672/1361), e1+e2 split decl+assign in 4 forms (129-135 insns), ca/cb/cresult at mesh scope, h as CSE of (float)half (3 forms) and h declared after t/a/b (4 positions, 52-56 insns), reorder.py over the prologue and triangle-body statement blocks (no order better than 49 insns).
// 2026-12-09 (iteration 116, rung 2b, ~30 compiles, nothing kept): call fence via a forceinline `float& Cell(m, i)` on the m13 store (alone, with m12, with a later `if (h < 0)` use of h) leaves push/lea above the fadd (the plain reference helper does not fence; the use probe grows the size to 1393); double t/a/b/h/m13Scaled (any subset, accumulated double m12/m13 sums) 1369-1376 bytes, 613-758 diff, h stays on the x87 stack; volatile h alone 1376/598 diff, plus volatile faceCount read in the tri loop condition 1382, mesh->vertices read in the body 1382: none reaches 1372 or beats 758 clean. Left: h memory-homed (`fst [h]`, `fadd [h]`), push/lea after the m13 fadd, mesh edx / pointer esi.
// 2026-12-13 (iteration 132, rung 3b, ~40 compiles, nothing kept): clean source unchanged (1371/1372, 758 diff, insdiff --norm 35). With the old volatile m12 pair it is 1372/38 diff, 20 insdiff lines (left: second `fadd [h]` after the At() lea, mesh edx / clear pointer esi); `m13` as volatile store/read, `v13` temp, `ml` list local: worse. Mesh register: an extra pre-CSE read of mesh (`if (!mesh->faceCount) continue;` after idx) flips it to the original's edx/esi (10 insdiff lines) but adds a test (1380 bytes; `<= 0`, `< 1`, `(unsigned)== 0u`, `0 >=` 1374-1384); `mesh2` alias for faceCount/vertexCount, `ShadowMesh&`, no mesh local (`node->begin[i]->`, 1382), idx declared first, vc hoist, `(int)` count cast, bare `mesh->faceCount;`: no effect or worse. Lead: find a real mesh read that costs no code (it must be counted before CSE); steered variant in scratch/steered_volatile_m12.cpp of that workspace.
// 2026-12-13 (iteration 137, rung 3b, ~45 compiles): natural change kept: `float t = (float)half - kTwo;` (h no longer feeds t) makes h memory-homed like the original (`fst/fadd [h]`, no volatile): 1371/1372, 758 diff, 35 insdiff -> 1372/1372, 38 diff, 22 insdiff (left: push/lea of the At() call sit before the m12 fld instead of between the two stores; mesh esi / clear pointer edx vs original edx/esi). No effect: X87Cross output-first or swapped (stores already match), ca/cb/cresult orders, cross declared later (worse), v2-first (worse), m12/m13 commutes, Cell() fence helper on m12 (same) / m13 (48), m13 first (26), At before m12 or m13 (worse), fc/vc hoists, pointer end clear loop, int i, mesh const/outside.
// 2026-12-13 (iteration 138, rung 3b, ~76 compiles): kept (natural, byte-neutral 38/38): the CROSS() asm macro and its ca/cb/cresult locals replaced by the shared X87Cross(&cross.x, &e1.x, &e2.x), whose right-to-left argument homes give the original's b, a, o store order. e1/e2 slot swap SOLVED as a lever: e1 needs one more counted reference than e2 (probe `if (e1.x == kTwo) return;` after the cross gives the original e1 -0x58 / e2 -0x64 and pointer homes exactly; an extra e2 read does nothing); no code-neutral form found: e1 -= *v0 operator (either side), `e1.x = e1.x - v0->x`, Vec3 e1(*v1), reference/pointer alias, (void)e1, cast argument, both copies before the subtractions (code order follows source). push/lea: lever (k) `*(volatile float*)&m[12] = m[12] + h;` puts push after the m12 store (31 -> 30 insns) but lea stays after the m13 fadd (orig before); both stores volatile, m13 first, volatile h read worse; direct DAT_00509600.m spellings, row pointer/reference, At() after the globals: same or worse. Lever (s) (surf/o/lx/proj/tri/x locals added or removed): no flip anywhere. Mesh register: verts read in the body (1369), do-while tri loop (60), pv alias / ProjVertex& clear loop (48), split mesh decl, k at function scope: same or worse. Steered variant: scratch/steered_k12.cpp.
// 2026-12-13 (iteration 140, rung 3b, ~80 compiles, nothing kept): e1/e2 slots are COUNT-ranked, not live-range: probes after the cross (e1+1 -> original slots; e1+1,e2+1 tie -> ours; e2 read then e1 read -> ours; e1+2,e2+1 -> original; e1+1,e2+2 -> ours), so e1 needs a real counted read. No-code references count 0 (explicit e1.~Vec3(), discarded e1.X(), (void)&e1, const Vec3& alias read, e1 = e1); spellings e1/e2 -= *v0, e = e - v0, e1.Z() getter, += -v0 (same 38); e2/e1 split ctor+assign (1360, reshuffled); `&e1.x - 3` as e2 address (DSE breaks e2); lever (s) 1-8 unused initialised locals at function top / loop body: slots unchanged (38 or 51/52). The tri body has no branch before the e1 code, so lever (o) cannot reach e1. Mesh: (mesh ? mesh : mesh) selects at verts/idx/vertexCount/faceCount, mesh re-assigned, `meshes` list local, node->begin[i] re-read, duplicated faceCount break in both FillTriangle arms (1434): none flips esi/edx. push/lea: comma forms in At()'s argument and this (alone and with lever k), `first` index variable, list reference after m12: same 38 or worse.
// 2026-12-17 (iteration 250, ~45 compiles): KEPT (natural, removes a pun): the typed node `MeshNode* node = obj->meshes.At(0)` with `node->chunks.size()` / `node->chunks[i]` instead of the raw ShadowMeshNodeRaw view: 38 -> 29 differing bytes, insdiff --norm 22 -> 4 lines; mesh edx / clear pointer esi now match the original. Left: `push 0` and `lea ecx` of the At() call sit before the m12 `fld` (original after the m12 store; with the lever-(k) volatile m12 store the push moves right and only lea/fadd [h] order is left, insdiff 2; steering not kept in a NONMATCHING function). No effect on the typed base: At(0) before/after m12/m13/m13Scaled/at function top (worse, 1381-1383), g_scanline/g_pitch before m12/m13 or before the call (705-759), m13 after the call, m13 first (8 lines), node const / const-first / u suffix / i outside the loop (33) / double At(), chunks.size() vs begin?end-begin:0 in the loop (51) or as a count local (1395), int i (1375), h declared after t/a/b (635), m12 temp / `m[12] = m[12] + h`, volatile h reads (m13 read 1376, m12 read 25 bytes / 8 lines), MeshList* local, comma forms (same as plain).
// 2026-12-18 (iteration 271, ~3 compiles, nothing kept): `Vec3 e1; e1 = *v1;` (one more e1 reference, e2 unchanged): slots unchanged (e1 still -0x64), the e1 block's schedule changes, 48 differing. The push 0 / lea of the At() call sit above the m12 store because nothing orders them after it; in the original they follow `fstp m12` as if the m12 store were issued first (cf. the iteration-258 finding: stores through an inlined helper's reference parameter issue first), but no natural helper here is evidenced.
// 2026-12-21 (iteration 284, ~14 compiles): 47 -> 14 differing (1372 B), raw insdiff -/+ lines 52 -> 4, --norm 12 -> 4; x87check
// --sym --resolve --locals 0 regrouped. Kept: (1) the v2 projection as the v0 / v1 accumulator chains (`qe = m[4] * v2->y; qe = m[0] *
// v2->x + qe; ...`, the original loads m[4] * y first; the iteration-279 parenthesised form loaded m[0] * x first; the exact 0x454d10
// spells its row dots as the same chain, src/unk_452b20.cpp): 47 -> 34 alone;
// (2) e1 / e2 -> edge1 / edge2, a name-keyed frame tie between the equally counted edges (u/v, ab/ac, s1/s2, e01/e02, da/db, a1/a2
// keep ours; edge1/edge2 and edgeA/edgeB give the original's -0x58 / -0x64): 47 -> 27 alone, both 14. Not kept: the v2 pairs swapped
// inside the parentheses (identical bytes), the g_origin product operands swapped (`m[2] * m[14]` ...: identical; the original loads
// m[14] / m[13] / m[12] first in .x and m[13] / m[12] in .y / .z, ours the row element: a relocation-masked commutative tie, no bytes).
// Left: `push 0` / `lea ecx` of the At() call above the m[12] fld (original after the m[12] store).
// 2026-12-21 (iteration 285, ~30 compiles): 14 differing unchanged (1372 B, raw insdiff 4). Kept (byte-identical, readability): the
// one-use temp m13Scaled dropped, `m[13] = -(b * m[13]); m[12] += h; m[13] += h;` (VC6 forwards the first m[13] store into the add;
// `m[13] *= -b` and `-m[13] * b` give the same bytes). The push / lea of the At() call stay right after the m[9] store whatever the
// m block looks like: one-expression `-(b * m[13]) + h` is folded to `h - b * m[13]` (fsubr, 1360-1362 B), m12 first (1360), m13 fully
// first (13 differing, fp order moved), the m13 read before m[9] / m[1] (1382-1388), an unrelated global in place of m[13] (push still
// after m[9]: not an m9 -> m13 alias stall), DAT_00509600.m[..] spellings, Row(3).x / .y and a `Vec3&` Row(3) alias, `const float&`
// and `float*` aliases of h, an inline FirstNode(obj) for the At() call, by-reference Shift(x, y, d) / Shift(m, const float& d)
// helpers: all identical. Probe only: the volatile m[12] store puts push after it but lea after the next fadd [h] (9 differing):
// in the original the fadd waits, as if the h load depended on the m[12] store. Left: the push / lea position.
// 2026-12-21 (iteration 286, ~12 compiles): 14 differing unchanged, nothing kept. How h reaches the function: a plain local of this
// function, not a member, global or reference: the original writes it with `fst [ebp-0x10]` straight after the fild of half (half
// itself in obj's dead parameter home [ebp+8]) and reads it only in the two `fadd [ebp-0x10]`; the slot is reused afterwards for the
// triangle counter (`mov [ebp-0x10],0` at 0x4723ac), so h is dead after the m block and not address-taken (callers pass only obj:
// RasteriseObject(lead) / RasteriseObject(casters[i])). Probe: h address-taken through a real call (`ProbeUse(&h)` after the At() call)
// makes every m store a possible alias of h, but push / lea stay right after the m[9] store, so h aliasing is not what holds them
// in the original. No effect (identical 14): m declared before Multiply, `float* const m`, node declared at the top, surf read after
// the call, by-value ShiftXY(float*, dx, dy) inline / __forceinline, Shift(float*, d), ShiftXY(SceneTransform&, dx, dy); h after a / b
// 1380 B / 677. Left: the push / lea position (a scheduler placement no aliasing or helper form reproduces).
// 2026-12-22 (iteration 289, ~16 compiles, 14 unchanged, nothing kept): the At() call: an inline accessor returning through a named
// local (`MeshNode* n = o->meshes.At(0); return n;`, 18: also moves the node reload at the chunk-loop latch) or without it (14);
// node declared at the function top (14); a dead `MeshNode* node = 0;` or a `MeshList* list = &obj->meshes;` between the m[12] and
// m[13] adds (14: the call setup does not follow IL position); const h (14); scale rows as `m = b * m`, `m = m * b`, `m = a * m`,
// `m = m * a` (14 each); `h + m[k]` and `m[13] = m[13] + h` (14). Probe (m[9] scaling dropped): push / lea move to after the m13
// fchs, so the placement is latency-driven fill, not anchored to a statement; the original's fp stream is identical to ours, so
// what differs is an invisible dependence or priority of the fp ops. Probe: g_origin through `const ScenePoint& p =
// DAT_00509600.translation()` re-associates the sums (behaviour difference: not usable).
void ParallelShadow::RasteriseObject(ModelObject* obj)
{
    DAT_00509600.Multiply(&obj->world, &DAT_00509640);
    DAT_00509580.SetInverseOf(DAT_00509600);
    ShadowSurface* surf = surface;
    int half = surf->size >> 1;
    float* m = DAT_00509600.m;
    // 2026-12-20 (iteration 279 merge): behaviour fix -- the original keeps (a + b) + c in the g_origin sums and the v2 projection;
    // VC6 re-associated ours (found with insdiff --resolve / x87check --resolve, iteration 279 sweep). Previous lines without the inner
    // parentheses: commit d8a61fb.
    g_origin.x = -((m[14] * m[2] + m[13] * m[1]) + m[12] * m[0]);
    g_origin.y = -((m[6] * m[14] + m[5] * m[13]) + m[4] * m[12]);
    g_origin.z = -((m[10] * m[14] + m[9] * m[13]) + m[8] * m[12]);
    float h = (float)half;
    float t = (float)half - kTwo;
    float a = t / DAT_005096e0;
    float b = t / DAT_005096dc;
    m[0] *= a;
    m[4] *= a;
    m[8] *= a;
    m[12] *= a;
    m[1] *= b;
    m[5] *= b;
    m[9] *= b;
#if 0 // 2026-12-21 (iteration 285): the one-use temp m13Scaled dropped; the y row scale and the translation are written as the
      // scale-then-shift they are (identical bytes: VC6 forwards the m[13] store into the `+= h`). Old lines (commit 58c078a):
    float m13Scaled = -(b * m[13]);
    m[12] += h;
    m[13] = m13Scaled + h;
#endif
    m[13] = -(b * m[13]);
    m[12] += h;
    m[13] += h;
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
