// 2026-12-14 (iteration 173): SkidFrustum ctor/dtor 0x4653f0/0x465460 are implicit COMDAT members placed after the module pair 0x4653c0; not split.
// Rear-view mirror (0x464ab0-0x4653ef, stub 0x4653c0; SkidFrustum ctor/dtor 0x4653f0/0x465460).
// Map: analysis/range-4649f0.md section 1.
#include <string>
#include "unk_45e480.h"
#include "stage.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_4741a0.h"
#include "unk_464ab0.h"

// The mirror rectangle in 1024x768 units (x, y, width, height), file-scope statics with an empty
// destructor. original: 0x464ab0..0x464b40
static Vec2 s_mirrorPos(352.0f, 8.0f);
static Vec2 s_mirrorSize(320.0f, 80.0f);
static DrawContext s_context;       // 0x509250
// 2026-12-15 (iteration 236): was `static MirrorView s_view;           // 0x509080` (MirrorView is the Camera)
static Camera s_view;               // 0x509080
// 2026-12-20 (iteration 283): the frustum is ViewFrustum (include/view_frustum.h; SkidFrustum / MirrorFrustum were views of it).
// Old line (6fad110):
#if 0
static SkidFrustum s_frustum;       // 0x508f68
#endif
static ViewFrustum s_frustum;       // 0x508f68

// 2026-12-15 (iteration 218): the mirror reads the CarBody (MirrorBody was a view): its eye is SceneNode::boundsA.c (0xb8) with the front z / blended
// height from boundsA.b (0xb4 / 0xb0) and world.m[17] (0xa4), the camera axes local.m rows 0 / 1 / 2 (0x20 / 0x30 / 0x40), the world rows at 0x60 / 0x70 / 0x80.
// The negated rows are the original's Vec3 (Vec3::operator-() 0x4203b0), which this decomp spells apart from ScenePoint / float rows: AsVec3 names them as one.
// 2026-12-20 (iteration 282): the rows are read through SceneTransform::Row (the matrix's own row accessor); AsVec3 is retired. Old line:
#if 0
static inline Vec3& AsVec3(float* row) { return *(Vec3*)row; }
#endif
// 2026-12-15 (iteration 224): ScenePoint is a typedef of Vec3: the ScenePoint overload is an identity and is gone (the eyes read boundsA.c directly):
#if 0
static inline Vec3& AsVec3(ScenePoint& p) { return p; }
#endif

void EmptyFunction();          // the folded empty function 0x48e660

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

// Passes a float through an inline function's parameter (the copy then goes through the FPU).
inline float PassFloat(float v)
{
    return v;
}

// 2026-12-17 (iteration 259): SetProjection is the shared inline of include/rallytrophy.h (RenderDevice::vf51); the three call
// sites pass DAT_0056b0ac itself (they passed `(RaceDeviceSlots*)DAT_0056b0ac`, commit a150de8). Old text:
#if 0
// Programs the projection (field of view, aspect 1, near, far) through the renderer's float slot.
inline void SetProjection(RaceDeviceSlots* device, float fov, float nearPlane, float farPlane)
{
    device->SetClear(fov, 1.0f, nearPlane, farPlane, 1);
}
#endif

// Transforms *point by *matrix (row vectors, translation at +0x30) into *result.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define MIRROR_TRANSFORM() \
    __asm mov ecx, point \
    __asm mov edx, matrix \
    __asm mov eax, offset s_view + 0x14 \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+16] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+20] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+24] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+32] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+36] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+40] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+48] \
    __asm fxch st(1) \
    __asm fadd dword ptr [edx+52] \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+56] \
    __asm fxch st(1) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+8] \
    __asm fstp dword ptr [eax+4]

// FUNCTION: RALLYTROPHY 0x464c10
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// Builds the mirror camera (eye placed on the car body, axes copied with the forward rows negated, so it looks
// backwards) into s_view, programs the device with it, initialises the visibility frustum, then restores the
// caller's `view` matrix and projection.
// Evaluating eye height through body->m0[17] before declaring the matrix alias reproduces the target's in-place
// `add eax,0x60` schedule. Exact 645-byte match, 47 relocations.
void Car::SetupMirrorCamera(ViewManager* view)
{
    s_view.fov = 1.5707964f;
    s_view.nearPlane = 1.0f;
    s_view.farPlane = 100.0f;
    CarBody* body = this->body;
    Vec3 eye = body->boundsA.c;
    eye.z = body->boundsA.b.z;
    eye.y = body->boundsA.b.y * 0.85f + body->world.m[17] * 0.15f;
    const float* matrix = body->world.m;
    const float* point = (const float*)&eye;
    MIRROR_TRANSFORM();
    CarBody* b = this->body;
    s_view.local.m[0] = b->local.m[0];
    s_view.local.m[1] = b->local.m[1];
    s_view.local.m[2] = b->local.m[2];
    s_view.local.m[4] = b->local.m[4];
    s_view.local.m[5] = b->local.m[5];
    s_view.local.m[6] = b->local.m[6];
#if 0 // 2026-12-20 (iteration 282): the forward row through SceneTransform::Row. Old line (f3876b9):
    AsVec3(&s_view.local.m[8]) = -AsVec3(&b->local.m[8]);
#endif
    s_view.local.Row(2) = -b->local.Row(2);
    s_view.world.m[0] = b->world.m[0];
    s_view.world.m[1] = b->world.m[1];
    s_view.world.m[2] = b->world.m[2];
    s_view.world.m[4] = b->world.m[4];
    s_view.world.m[5] = b->world.m[5];
    s_view.world.m[6] = b->world.m[6];
#if 0 // 2026-12-20 (iteration 282): the forward row through SceneTransform::Row. Old line (f3876b9):
    AsVec3(&s_view.world.m[8]) = -AsVec3(&b->world.m[8]);
#endif
    s_view.world.Row(2) = -b->world.Row(2);
    s_view.world.m[12] = s_view.position.x;
    s_view.world.m[13] = s_view.position.y;
    s_view.world.m[14] = s_view.position.z;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `RaceDeviceSlots* device = (RaceDeviceSlots*)DAT_0056b0ac;`: commit f85f30c).
    RenderDevice* device = g_renderDevice;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `device->SetMatrix(s_view.world.m, 1);`: commit f85f30c).
    device->SetCameraMatrix(s_view.world.m, 1);
    SetProjection(g_renderDevice, s_view.fov, s_view.nearPlane, s_view.farPlane);
    // 2026-12-20 (iteration 283): ViewFrustum::Init (previous line `((SkidFrustum*)&s_frustum)->Init(DAT_0056b0ac);`: commit 6fad110).
    s_frustum.Init(g_renderDevice);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `device = (RaceDeviceSlots*)DAT_0056b0ac;`: commit f85f30c).
    device = g_renderDevice;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `device->SetMatrix(view->world.m, 1);`: commit f85f30c).
    device->SetCameraMatrix(view->world.m, 1);
    SetProjection(g_renderDevice, view->fov, view->nearPlane, view->farPlane);
}

// 2026-12-20 (iteration 282): a Car member (Car::DrawCar calls it on the viewer car with the other car's CarBody); the object is that
// SceneNode: flags 0x0c, world 0x60, boundsA 0xa0 (MirrorObject retired). Old lines (f3876b9):
#if 0
int MirrorCar::CanSee(MirrorObject* object)
{
    int visible = 0;
    if (DAT_00501308 && DAT_0050146c && !(object->flags & 3)) {
        if (((MirrorFrustum*)&s_frustum)->TestSphere(object->sphere, object->matrix)) {
            visible = 1;
        }
    }
    return visible;
}
#endif
// FUNCTION: RALLYTROPHY 0x464ea0
// True when the mirror is enabled and the scene object (flags & 3 clear) has its bounding sphere inside the
// mirror frustum.
int Car::CanSee(CarBody* body)
{
    int visible = 0;
    if (g_options.mirrorEnabled && g_race.replaySpeed && !(body->flags & 3)) {
        // 2026-12-20 (iteration 283): ViewFrustum::TestSphere (previous line
        // `if (((MirrorFrustum*)&s_frustum)->TestSphere(&body->boundsA, body->world.m)) {`: commit 6fad110).
        if (s_frustum.TestSphere(&body->boundsA, body->world.m)) {
            visible = 1;
        }
    }
    return visible;
}

// FUNCTION: RALLYTROPHY 0x464ef0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// Renders the rear-view mirror: same camera as 0x464c10, then a second scene pass (stage, shadows, lights) into
// the mirror rectangle of the viewport, restoring the viewport and render states afterwards.
// Reuse the member expression for eye height before declaring the matrix pointer to get the in-place `add
// eax,0x60` schedule.
// History: analysis/history/unk_464ab0.md
void Car::DrawMirror(float dt)
{
    if (!g_options.mirrorEnabled) {
        return;
    }
    s_view.fov = 1.5707964f;
    s_view.nearPlane = 1.0f;
    s_view.farPlane = 100.0f;
    Vec3 eye = body->boundsA.c;
    eye.z = body->boundsA.b.z;
    eye.y = body->boundsA.b.y * 0.85f + body->world.m[17] * 0.15f;
    const float* matrix = body->world.m;
    const float* point = (const float*)&eye;
    float* result = &s_view.position.x;
    MIRROR_TRANSFORM();
    CarBody* b = body;
    s_view.local.m[0] = b->local.m[0];
    s_view.local.m[1] = b->local.m[1];
    s_view.local.m[2] = b->local.m[2];
    s_view.local.m[4] = b->local.m[4];
    s_view.local.m[5] = b->local.m[5];
    s_view.local.m[6] = b->local.m[6];
#if 0 // 2026-12-20 (iteration 282): the forward row through SceneTransform::Row. Old line (f3876b9):
    AsVec3(&s_view.local.m[8]) = -AsVec3(&b->local.m[8]);
#endif
    s_view.local.Row(2) = -b->local.Row(2);
    s_view.world.m[0] = b->world.m[0];
    s_view.world.m[1] = b->world.m[1];
    s_view.world.m[2] = b->world.m[2];
    s_view.world.m[4] = b->world.m[4];
    s_view.world.m[5] = b->world.m[5];
    s_view.world.m[6] = b->world.m[6];
#if 0 // 2026-12-20 (iteration 282): the forward row through SceneTransform::Row. Old line (f3876b9):
    AsVec3(&s_view.world.m[8]) = -AsVec3(&b->world.m[8]);
#endif
    s_view.world.Row(2) = -b->world.Row(2);
    s_view.world.m[12] = s_view.position.x;
    s_view.world.m[13] = s_view.position.y;
    s_view.world.m[14] = s_view.position.z;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetRenderState(0xe, 1);`: commit f85f30c).
    g_renderDevice->SetRenderState(RS_MIRRORED, 1);
    s_context.ClearViews();
    EmptyFunction();
    Stage* stage = stageRef.stage;
    stageRef.stage->CollectVisible(&s_view, &s_context);
    DrawContext* ctx = &s_context;
    // 2026-12-24 (iteration 341): whole assignments as in the race loop, and the store of ambient.x is no longer written twice; the density goes through
    // the FPU (PassFloat). Previous lines: commit 14e29c31.
    ctx->ambient = stage->scene.ambientColor;
    ctx->fogColor = stage->scene.fogColor;
    ctx->fog.x = stage->scene.fog.x;
    ctx->fog.y = stage->scene.fog.y;
    ctx->fog.z = PassFloat(stage->scene.fog.z);
    ctx->fogMode = g_detail.fog ? stage->scene.fogMode : 0;
    // 2026-12-18 (iteration 267): the context is passed as the DrawContext (was `(int)&s_context`). Old line:
#if 0
    DAT_00501450->DrawSetupExcept((int)&s_context, &s_view, this);
#endif
    g_race.netRace->DrawSetupExcept(&s_context, &s_view, this);
#if 0 // 2026-12-20 (iteration 282): 0x4b8310 is DrawContext::Slot1 (include/unk_4b7a40.h; MirrorContext's declaration retired). Old line (f3876b9):
    ctx->FUN_004b8310(0);
#endif
    s_context.UpdateWorldTransforms(0);
    int vx, vy, vw, vh;
    float mx = g_screenScaleX; mx *= s_mirrorPos.x;
    int x = FloatToInt(mx);
    float my = g_screenScaleY; my *= s_mirrorPos.y;
    int y = FloatToInt(my);
    int w = FloatToInt(s_mirrorSize.x * g_screenScaleX);
    int h = FloatToInt(s_mirrorSize.y * g_screenScaleY);
    g_renderDevice->GetViewport(&vx, &vy, &vw, &vh);
    g_renderDevice->SetViewport(x, y, w, h);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `RaceDeviceSlots* device = (RaceDeviceSlots*)DAT_0056b0ac;`: commit f85f30c).
    RenderDevice* device = g_renderDevice;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `device->Slot24(2);`: commit f85f30c).
    device->Clear(CLEAR_DEPTH);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `device = (RaceDeviceSlots*)DAT_0056b0ac;`: commit f85f30c).
    device = g_renderDevice;
    device->SetRenderState(RS_CULL_MODE, CULL_CLOCKWISE);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `device = (RaceDeviceSlots*)DAT_0056b0ac;`: commit f85f30c).
    device = g_renderDevice;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `device->SetMatrix(s_view.world.m, 1);`: commit f85f30c).
    device->SetCameraMatrix(s_view.world.m, 1);
    SetProjection(g_renderDevice, s_view.fov, s_view.nearPlane, s_view.farPlane);
    // 2026-12-19 (iteration 276): the RenderDevice (previous line `s_context.FUN_004b7c80((RaceDeviceSlots*)DAT_0056b0ac, &s_view);`: commit bed2c18).
    s_context.CullViews(g_renderDevice, &s_view);
    // 2026-12-18 (iteration 265): the mirror's camera is passed as the Camera (was `(int)&s_view`). Old line:
#if 0
    DAT_00501450->DrawShadowsExcept((int)&s_context, (int)&s_view, this);
#endif
    // 2026-12-18 (iteration 266): the context is passed as the DrawContext (was `(int)&s_context`). Old line:
#if 0
    DAT_00501450->DrawShadowsExcept((int)&s_context, &s_view, this);
#endif
    g_race.netRace->DrawShadowsExcept(&s_context, &s_view, (Car*)this);
    // 2026-12-19 (iteration 276): the RenderDevice (previous line `stageRef.stage->RenderSky((RaceDeviceSlots*)DAT_0056b0ac, &s_view);`: commit bed2c18).
    stageRef.stage->RenderSky(g_renderDevice, &s_view);
    // 2026-12-19 (iteration 276): the RenderDevice (previous line `s_context.FUN_004b8160((RaceDeviceSlots*)DAT_0056b0ac, &s_view);`: commit bed2c18).
    s_context.DrawViews(g_renderDevice, &s_view);
    // 2026-12-18 (iteration 267): the context and the camera are passed typed. Old line:
#if 0
    DAT_00501450->DrawLightsExcept((int)&s_context, (int)&s_view, this);
#endif
    g_race.netRace->DrawLightsExcept(&s_context, &s_view, this);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `device = (RaceDeviceSlots*)DAT_0056b0ac;`: commit f85f30c).
    device = g_renderDevice;
    device->SetRenderState(RS_CULL_MODE, CULL_CLOCKWISE);
    g_race.netRace->DrawNameTags(&s_view);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `device = (RaceDeviceSlots*)DAT_0056b0ac;`: commit f85f30c).
    device = g_renderDevice;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `device->Slot32(3);`: commit f85f30c).
    device->Flush(3);
    // 2026-12-19 (iteration 276): the RenderDevice (previous line `stageRef.stage->UpdateWeather((RaceDeviceSlots*)DAT_0056b0ac, &s_view, &s_context, 0.0f);`: commit bed2c18).
    stageRef.stage->UpdateWeather(g_renderDevice, &s_view, &s_context, 0.0f);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `device = (RaceDeviceSlots*)DAT_0056b0ac;`: commit f85f30c).
    device = g_renderDevice;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `device->Slot32(3);`: commit f85f30c).
    device->Flush(3);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `device = (RaceDeviceSlots*)DAT_0056b0ac;`: commit f85f30c).
    device = g_renderDevice;
    device->SetRenderState(RS_MIRRORED, 0);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `device = (RaceDeviceSlots*)DAT_0056b0ac;`: commit f85f30c).
    device = g_renderDevice;
    device->SetRenderState(RS_CULL_MODE, CULL_COUNTERCLOCKWISE);
    g_renderDevice->SetViewport(vx, vy, vw, vh);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `device = (RaceDeviceSlots*)DAT_0056b0ac;`: commit f85f30c).
    device = g_renderDevice;
    device->SetRenderState(RS_FOG, 0);
}

// Compiler-generated pieces of the file-scope statics (four per static: init-table wrapper, constructor,
// atexit registration, destructor thunk) and of the SkidFrustum member functions. Symbols: objdump -t.

// FUNCTION: RALLYTROPHY 0x464ab0
// SYMBOL: _$E21
typedef void Generated_464ab0();

// FUNCTION: RALLYTROPHY 0x464ac0
// SYMBOL: _$E18
typedef void Generated_464ac0();

// FUNCTION: RALLYTROPHY 0x464ae0
// SYMBOL: _$E20
typedef void Generated_464ae0();

// FUNCTION: RALLYTROPHY 0x464af0
// SYMBOL: _$E19
typedef void Generated_464af0();

// FUNCTION: RALLYTROPHY 0x464b00
// SYMBOL: _$E26
typedef void Generated_464b00();

// FUNCTION: RALLYTROPHY 0x464b10
// SYMBOL: _$E23
typedef void Generated_464b10();

// FUNCTION: RALLYTROPHY 0x464b30
// SYMBOL: _$E25
typedef void Generated_464b30();

// FUNCTION: RALLYTROPHY 0x464b40
// SYMBOL: _$E24
typedef void Generated_464b40();

// FUNCTION: RALLYTROPHY 0x464b50
// SYMBOL: _$E31
typedef void Generated_464b50();

// FUNCTION: RALLYTROPHY 0x464b60
// SYMBOL: _$E28
typedef void Generated_464b60();

// FUNCTION: RALLYTROPHY 0x464b70
// SYMBOL: _$E30
typedef void Generated_464b70();

// FUNCTION: RALLYTROPHY 0x464b80
// SYMBOL: _$E29
typedef void Generated_464b80();

// FUNCTION: RALLYTROPHY 0x464b90
// SYMBOL: _$E36
typedef void Generated_464b90();

// FUNCTION: RALLYTROPHY 0x464ba0
// SYMBOL: _$E33
typedef void Generated_464ba0();

// FUNCTION: RALLYTROPHY 0x464bb0
// SYMBOL: _$E35
typedef void Generated_464bb0();

// FUNCTION: RALLYTROPHY 0x464bc0
// SYMBOL: _$E34
typedef void Generated_464bc0();

// FUNCTION: RALLYTROPHY 0x464bd0
// SYMBOL: _$E41
typedef void Generated_464bd0();

// FUNCTION: RALLYTROPHY 0x464be0
// SYMBOL: _$E38
typedef void Generated_464be0();

// FUNCTION: RALLYTROPHY 0x464bf0
// SYMBOL: _$E40
typedef void Generated_464bf0();

// FUNCTION: RALLYTROPHY 0x464c00
// SYMBOL: _$E39
typedef void Generated_464c00();

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x4653c0
// SYMBOL: _$E48
typedef void Generated_4653c0();

// FUNCTION: RALLYTROPHY 0x4653e0
// SYMBOL: _$E47
typedef void Generated_4653e0();

// The implicit SkidFrustum constructor and destructor (two vector iterators over the 6-plane arrays); the
// second SkidFrustum static of the 0x4b7xxx file uses the same bodies.
// 2026-12-20 (iteration 283): they are ViewFrustum's (include/view_frustum.h): the FrustumPlane arrays, the 0x4b7xxx static is the
// DrawContext file's ViewFrustum. The old SYMBOL lines (6fad110) are kept in the `#if 0` blocks.

// FUNCTION: RALLYTROPHY 0x4653f0
#if 0
// SYMBOL: ??0SkidFrustum@@QAE@XZ
#endif
// SYMBOL: ??0ViewFrustum@@QAE@XZ
typedef void Generated_4653f0();

// FUNCTION: RALLYTROPHY 0x465460
#if 0
// SYMBOL: ??1SkidFrustum@@QAE@XZ
#endif
// SYMBOL: ??1ViewFrustum@@QAE@XZ
typedef void Generated_465460();
