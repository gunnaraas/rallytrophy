// ViewFrustum ctor/dtor 0x4653f0/0x465460 are COMDAT members placed after the module pair 0x4653c0; not split.
// Rear-view mirror (0x464ab0-0x4653ef, stub 0x4653c0; ViewFrustum ctor/dtor 0x4653f0/0x465460).
// Map: analysis/range-4649f0.md section 1.
#include <string>
#include "car.h"
#include "stage.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "skid_marks.h"
#include "car_mirror.h"
#include "view_frustum.h"

// The mirror rectangle in 1024x768 units (x, y, width, height), file-scope statics with an empty
// destructor. original: 0x464ab0..0x464b40
static Vec2 s_mirrorPos(352.0f, 8.0f);
static Vec2 s_mirrorSize(320.0f, 80.0f);
static DrawContext s_context;       // 0x509250
static Camera s_view;               // 0x509080
static ViewFrustum s_frustum;       // 0x508f68

// The mirror reads the CarBody: its eye is SceneNode::boundsA.c (0xb8) with the front z / blended height from boundsA.b
// (0xb4 / 0xb0) and world.m[17] (0xa4), the camera axes local.m rows 0 / 1 / 2 (0x20 / 0x30 / 0x40), the world rows at
// 0x60 / 0x70 / 0x80. The negated rows are the original's Vec3 (Vec3::operator-() 0x4203b0).

void EmptyFunction();          // the folded empty function 0x48e660

// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

// Passes a float through an inline function's parameter (the copy then goes through the FPU).
// fakematch: 2026-12-25 (iteration 361, untagged until now): the helper is ours; the plain copy of fog.z is an integer move (24 bytes differ).
inline float PassFloat(float v)
{
    return v;
}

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
    Vec3 eye = body->ownBounds.center;
    eye.z = body->ownBounds.max.z;
    eye.y = body->ownBounds.max.y * 0.85f + body->world.m[17] * 0.15f;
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
    s_view.local.Row(2) = -b->local.Row(2);
    s_view.world.m[0] = b->world.m[0];
    s_view.world.m[1] = b->world.m[1];
    s_view.world.m[2] = b->world.m[2];
    s_view.world.m[4] = b->world.m[4];
    s_view.world.m[5] = b->world.m[5];
    s_view.world.m[6] = b->world.m[6];
    s_view.world.Row(2) = -b->world.Row(2);
    s_view.world.m[12] = s_view.position.x;
    s_view.world.m[13] = s_view.position.y;
    s_view.world.m[14] = s_view.position.z;
    RenderDevice* device = g_renderDevice;
    device->SetCameraMatrix(s_view.world.m, 1);
    SetProjection(g_renderDevice, s_view.fov, s_view.nearPlane, s_view.farPlane);
    s_frustum.Init(g_renderDevice);
    device = g_renderDevice;
    device->SetCameraMatrix(view->world.m, 1);
    SetProjection(g_renderDevice, view->fov, view->nearPlane, view->farPlane);
}

// A Car member (Car::DrawCar calls it on the viewer car with the other car's CarBody).
// FUNCTION: RALLYTROPHY 0x464ea0
// True when the mirror is enabled and the scene object (flags & 3 clear) has its bounding sphere inside the
// mirror frustum.
int Car::CanSee(CarBody* body)
{
    int visible = 0;
    if (g_options.mirrorEnabled && g_race.replaySpeed && !(body->flags & 3)) {
        if (s_frustum.TestSphere(&body->ownBounds, body->world.m)) {
            visible = 1;
        }
    }
    return visible;
}

// FUNCTION: RALLYTROPHY 0x464ef0
// Renders the rear-view mirror: same camera as 0x464c10, then a second scene pass (stage, shadows, lights) into
// the mirror rectangle of the viewport, restoring the viewport and render states afterwards.
// Reuse the member expression for eye height before declaring the matrix pointer to get the in-place `add
// eax,0x60` schedule.
// History: analysis/history/car_mirror.md
void Car::DrawMirror(float dt)
{
    if (!g_options.mirrorEnabled) {
        return;
    }
    s_view.fov = 1.5707964f;
    s_view.nearPlane = 1.0f;
    s_view.farPlane = 100.0f;
    Vec3 eye = body->ownBounds.center;
    eye.z = body->ownBounds.max.z;
    eye.y = body->ownBounds.max.y * 0.85f + body->world.m[17] * 0.15f;
    const float* matrix = body->world.m;
    const float* point = (const float*)&eye;
    MIRROR_TRANSFORM();
    CarBody* b = body;
    s_view.local.m[0] = b->local.m[0];
    s_view.local.m[1] = b->local.m[1];
    s_view.local.m[2] = b->local.m[2];
    s_view.local.m[4] = b->local.m[4];
    s_view.local.m[5] = b->local.m[5];
    s_view.local.m[6] = b->local.m[6];
    s_view.local.Row(2) = -b->local.Row(2);
    s_view.world.m[0] = b->world.m[0];
    s_view.world.m[1] = b->world.m[1];
    s_view.world.m[2] = b->world.m[2];
    s_view.world.m[4] = b->world.m[4];
    s_view.world.m[5] = b->world.m[5];
    s_view.world.m[6] = b->world.m[6];
    s_view.world.Row(2) = -b->world.Row(2);
    s_view.world.m[12] = s_view.position.x;
    s_view.world.m[13] = s_view.position.y;
    s_view.world.m[14] = s_view.position.z;
    g_renderDevice->SetRenderState(RS_MIRRORED, 1);
    s_context.ClearViews();
    EmptyFunction();
    Stage* stage = this->stage;
    this->stage->CollectVisible(&s_view, &s_context);
    DrawContext* ctx = &s_context;
    // Whole assignments as in the race loop; the density goes through the FPU (PassFloat).
    ctx->ambient = stage->scene.ambientColor;
    ctx->fogColor = stage->scene.fogColor;
    ctx->fog.x = stage->scene.fog.x;
    ctx->fog.y = stage->scene.fog.y;
    ctx->fog.z = PassFloat(stage->scene.fog.z);
    ctx->fogMode = g_detail.fog ? stage->scene.fogMode : 0;
    g_race.netRace->DrawSetupExcept(&s_context, &s_view, this);
    s_context.UpdateWorldTransforms(0);
    int vx, vy, vw, vh;
    float mx = g_screenScale.x; mx *= s_mirrorPos.x;
    int x = FloatToInt(mx);
    float my = g_screenScale.y; my *= s_mirrorPos.y;
    int y = FloatToInt(my);
    int w = FloatToInt(s_mirrorSize.x * g_screenScale.x);
    int h = FloatToInt(s_mirrorSize.y * g_screenScale.y);
    g_renderDevice->GetViewport(&vx, &vy, &vw, &vh);
    g_renderDevice->SetViewport(x, y, w, h);
    RenderDevice* device = g_renderDevice;
    device->Clear(CLEAR_DEPTH);
    device = g_renderDevice;
    device->SetRenderState(RS_CULL_MODE, CULL_CLOCKWISE);
    device = g_renderDevice;
    device->SetCameraMatrix(s_view.world.m, 1);
    SetProjection(g_renderDevice, s_view.fov, s_view.nearPlane, s_view.farPlane);
    s_context.CullViews(g_renderDevice, &s_view);
    g_race.netRace->UpdateCarLightingExcept(&s_context, &s_view, (Car*)this);
    this->stage->RenderSky(g_renderDevice, &s_view);
    s_context.DrawViews(g_renderDevice, &s_view);
    g_race.netRace->DrawCarShadowsExcept(&s_context, &s_view, this);
    device = g_renderDevice;
    device->SetRenderState(RS_CULL_MODE, CULL_CLOCKWISE);
    g_race.netRace->DrawNameTags(&s_view);
    device = g_renderDevice;
    device->Flush(3);
    this->stage->UpdateWeather(g_renderDevice, &s_view, &s_context, 0.0f);
    device = g_renderDevice;
    device->Flush(3);
    device = g_renderDevice;
    device->SetRenderState(RS_MIRRORED, 0);
    device = g_renderDevice;
    device->SetRenderState(RS_CULL_MODE, CULL_COUNTERCLOCKWISE);
    g_renderDevice->SetViewport(vx, vy, vw, vh);
    device = g_renderDevice;
    device->SetRenderState(RS_FOG, 0);
}

// Compiler-generated pieces of the file-scope statics (four per static: init-table wrapper, constructor,
// atexit registration, destructor thunk) and of the SkidFrustum member functions. Symbols: objdump -t.

// FUNCTION: RALLYTROPHY 0x464ab0
// SYMBOL: _$E21

// FUNCTION: RALLYTROPHY 0x464ac0
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x464ae0
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x464af0
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x464b00
// SYMBOL: _$E26

// FUNCTION: RALLYTROPHY 0x464b10
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x464b30
// SYMBOL: _$E25

// FUNCTION: RALLYTROPHY 0x464b40
// SYMBOL: _$E24

// FUNCTION: RALLYTROPHY 0x464b50
// SYMBOL: _$E31

// FUNCTION: RALLYTROPHY 0x464b60
// SYMBOL: _$E28

// FUNCTION: RALLYTROPHY 0x464b70
// SYMBOL: _$E30

// FUNCTION: RALLYTROPHY 0x464b80
// SYMBOL: _$E29

// FUNCTION: RALLYTROPHY 0x464b90
// SYMBOL: _$E36

// FUNCTION: RALLYTROPHY 0x464ba0
// SYMBOL: _$E33

// FUNCTION: RALLYTROPHY 0x464bb0
// SYMBOL: _$E35

// FUNCTION: RALLYTROPHY 0x464bc0
// SYMBOL: _$E34

// FUNCTION: RALLYTROPHY 0x464bd0
// SYMBOL: _$E41

// FUNCTION: RALLYTROPHY 0x464be0
// SYMBOL: _$E38

// FUNCTION: RALLYTROPHY 0x464bf0
// SYMBOL: _$E40

// FUNCTION: RALLYTROPHY 0x464c00
// SYMBOL: _$E39

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x4653c0
// SYMBOL: _$E48

// FUNCTION: RALLYTROPHY 0x4653e0
// SYMBOL: _$E47

// The ViewFrustum constructor and destructor (two vector iterators over the FrustumPlane arrays); the ViewFrustum static
// of the DrawContext file uses the same bodies.

// FUNCTION: RALLYTROPHY 0x4653f0
// SYMBOL: ??0ViewFrustum@@QAE@XZ

// FUNCTION: RALLYTROPHY 0x465460
// SYMBOL: ??1ViewFrustum@@QAE@XZ
