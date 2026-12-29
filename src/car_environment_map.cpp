// Car environment-map draw (0x459230-0x45988f, stub 0x459860). Map: analysis/range-4563e0.md section 4.
#include <string>
#include "car.h"
#include "stage.h"
#include "race.h"
#include "rallytrophy.h"
#include "x87_xform.h"

void EmptyFunction();          // the folded empty function 0x48e660

// The draw context of the six-face render, a file-scope static with an empty destructor.
static DrawContext s_context;       // 0x508dc8

// Compiler-generated pieces of the DrawContext static (init-table wrapper, constructor thunk, atexit
// registration, destructor thunk). Symbols: objdump -t.

// FUNCTION: RALLYTROPHY 0x459230
// SYMBOL: _$E21

// FUNCTION: RALLYTROPHY 0x459240
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x459250
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x459260
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x459270
// SYMBOL: ?DrawEnvironmentMap@Car@@QAEXPAVCamera@@PAVDrawContext@@@Z
// Renders the surroundings of the car (stage and sky, seen from the middle of its box, up to 50 m) into its cube map.
// The first time all six faces are drawn, after that three per call: the odd ones and the even ones in turn.
void Car::DrawEnvironmentMap(Camera* view, DrawContext* context)
{
    if (!cubeMap) {
        return;
    }
    int vx, vy, vw, vh;
    g_renderDevice->GetViewport(&vx, &vy, &vw, &vh);
    g_renderDevice->PushRenderTarget();
    Camera lv;
    lv.fov = 1.5707964f;
    lv.nearPlane = 0.5f;
    lv.farPlane = 50.0f;
    lv.local = view->local;
    lv.world = view->world;
    // The point is the middle of the body's box.
    Vec3 p;
    p = body->ownBounds.min;
    p += body->ownBounds.max;
    p *= 0.5f;
    X87XformT(&lv.position.x, &p.x, body->local.m, &body->position.x);
    s_context.ClearViews();
    EmptyFunction();
    Stage* stage = this->stage;
    stage->CollectVisible(&lv, &s_context);
    s_context.ambient = stage->scene.ambientColor;
    s_context.UpdateWorldTransforms(0);
    int oldTarget = g_renderDevice->GetRenderState(RS_NO_BLENDING);
    g_renderDevice->SetRenderState(RS_NO_BLENDING, 1);
    int count = 1;
    unsigned start = 0;
    int frame = cubeMapDraws;
    if (frame > 0) {
        count = 2;
        if (frame & 1) {
            start = 1;
        }
    }
    cubeMapDraws = frame + 1;
    Texture* target = cubeMap;
    if (target->contentsValid == 0) {
        target->contentsValid = 1;
        start = 0;
        count = 1;
    }
    for (unsigned face = start; face < 6; face += count) {
        g_renderDevice->SetRenderTarget(cubeMap, face, 1, 1);
        g_renderDevice->Clear(CLEAR_DEPTH);
        Vec3 fwd, up;
        switch (face) {
        case 0:
            fwd.x = 1.0f;
            fwd.y = 0.0f;
            fwd.z = 0.0f;
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            break;
        case 1:
            fwd.x = -1.0f;
            fwd.y = 0.0f;
            fwd.z = 0.0f;
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            break;
        case 2:
            fwd.x = 0.0f;
            fwd.y = 1.0f;
            fwd.z = 0.0f;
            up.x = 0.0f;
            up.y = 0.0f;
            up.z = -1.0f;
            break;
        case 3:
            fwd.x = 0.0f;
            fwd.y = -1.0f;
            fwd.z = 0.0f;
            up.x = 0.0f;
            up.y = 0.0f;
            up.z = 1.0f;
            break;
        case 4:
            fwd.x = 0.0f;
            fwd.y = 0.0f;
            fwd.z = 1.0f;
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            break;
        case 5:
            fwd.x = 0.0f;
            fwd.y = 0.0f;
            fwd.z = -1.0f;
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            break;
        }
        SceneTransform m;
        SceneTransform b;
        // The original's unwind map has states 2 / 3 for fwd / up, constructed after Clear, before m (4) and b (5).
        // The three axes are the rows of the matrix, assigned whole.
        m.SetIdentity();
        m.Row(0) = CrossProduct(up, fwd);
        m.Row(1) = up;
        m.Row(2) = fwd;
        b = view->local;
        b.position = lv.position;
        lv.local = m;
        lv.local.Multiply(&b);
        lv.world = lv.local;
        g_renderDevice->SetCameraMatrix(lv.world.m, 1);
        g_renderDevice->SetPerspective(lv.fov, 1.0f, lv.nearPlane, lv.farPlane, 1);
        g_renderDevice->SetRenderState(RS_FOG, 0);
        s_context.CullViews(g_renderDevice, &lv);
        if (g_renderDevice->BeginScene()) {
            stage->RenderSky(g_renderDevice, &lv);
            s_context.DrawViews(g_renderDevice, &lv);
            g_renderDevice->EndScene();
        }
    }
    g_renderDevice->PopRenderTarget();
    g_renderDevice->SetRenderState(RS_NO_BLENDING, oldTarget);
    g_renderDevice->SetViewport(vx, vy, vw, vh);
    context->StampVisible();
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x459860
// SYMBOL: _$E28

// FUNCTION: RALLYTROPHY 0x459880
// SYMBOL: _$E27

// Empty or one-line members the linker folded with an identical function of another class.
void EmptyFunction() {}
