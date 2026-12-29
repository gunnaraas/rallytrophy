// ViewFrustum ctor/dtor 0x4653f0/0x465460 are COMDAT members placed after the module pair 0x4653c0; not split.
// Rear-view mirror (0x464ab0-0x4653ef, stub 0x4653c0; ViewFrustum ctor/dtor 0x4653f0/0x465460).
// Map: analysis/range-4649f0.md section 1.
#include <string>
#include "car.h"
#include "stage.h"
#include "race.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "view_frustum.h"

// The mirror rectangle in 1024x768 units (x, y, width, height), file-scope statics with an empty
// destructor. original: 0x464ab0..0x464b40
static Vec2 s_mirrorPos(352.0f, 8.0f);
static Vec2 s_mirrorSize(320.0f, 80.0f);
static DrawContext s_context;       // 0x509250
static Camera s_view;               // 0x509080
static ViewFrustum s_frustum;       // 0x508f68

// The eye of the mirror is in the middle of the front end of the body's box (SceneNode::ownBounds), at 85 % of the way from its bottom to its
// top: world.m[17] is ownBounds.min.y (0xa4), read through the matrix in front of it. The negated rows are the original's Vec3
// (Vec3::operator-() 0x4203b0).

void EmptyFunction();          // the folded empty function 0x48e660

#include "float_to_int.h"
#include "x87_xform.h"

// FUNCTION: RALLYTROPHY 0x464c10
// Builds the mirror camera (eye placed on the car body, axes copied with the forward rows negated, so it looks
// backwards) into s_view, programs the device with it, initialises the visibility frustum, then restores the
// caller's `view` matrix and projection.
void Car::SetupMirrorCamera(ViewManager* view)
{
    s_view.fov = 1.5707964f;
    s_view.nearPlane = 1.0f;
    s_view.farPlane = 100.0f;
    CarBody* body = this->body;
    Vec3 eye = body->ownBounds.center;
    // fakematch: 2026-12-28 (untagged until now): z before y; y first gives 3 bytes too few, here and in the other of the two mirror functions.
    eye.z = body->ownBounds.max.z;
    eye.y = body->ownBounds.max.y * 0.85f + body->world.m[17] * 0.15f;
    X87Xform(&s_view.position.x, &eye.x, body->world.m);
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
// True when the mirror is enabled, g_race.replaySpeed is not 0 and the scene object (flags & 3 clear) has its bounding sphere inside the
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
// Renders the rear-view mirror: same camera as SetupMirrorCamera, then a second scene pass (stage, shadows, lights) into
// the mirror rectangle of the viewport, restoring the viewport and render states afterwards.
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
    // fakematch: 2026-12-28 (untagged until now): z before y; y first gives 3 bytes too few, here and in the other of the two mirror functions.
    eye.z = body->ownBounds.max.z;
    eye.y = body->ownBounds.max.y * 0.85f + body->world.m[17] * 0.15f;
    X87Xform(&s_view.position.x, &eye.x, body->world.m);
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
    stage->CollectVisible(&s_view, &s_context);
    DrawContext* ctx = &s_context;
    ctx->ambient = stage->scene.ambientColor;
    ctx->fogColor = stage->scene.fogColor;
    // fakematch: 2026-12-28 (iteration 364): the local; the original copies the density alone through the FPU, `ctx->fog = stage->scene.fog` as in the race loop gives 24 differing bytes.
    float density = stage->scene.fog.z;
    ctx->fog.x = stage->scene.fog.x;
    ctx->fog.y = stage->scene.fog.y;
    ctx->fog.z = density;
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
// atexit registration, destructor thunk) and of the ViewFrustum member functions. Symbols: objdump -t.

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
