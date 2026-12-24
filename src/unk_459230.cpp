// Car environment-map draw (0x459230-0x45988f, stub 0x459860). Map: analysis/range-4563e0.md section 4.
#include <string>
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_464ab0.h"
#include "unk_459230.h"

void FUN_0048e660_plain();          // the folded empty function 0x48e660

// The draw context of the six-face render, a file-scope static with an empty destructor.
static DrawContext s_context;       // 0x508dc8

// Transforms *in by the 3x3 rows at *mat and adds *trans into *out (inline matrix multiply).
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define ENV_TRANSFORM() \
    __asm mov ecx, in \
    __asm mov edx, mat \
    __asm mov eax, out \
    __asm mov ebx, trans \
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
    __asm fadd dword ptr [ebx] \
    __asm fxch st(1) \
    __asm fadd dword ptr [ebx+4] \
    __asm fxch st(2) \
    __asm fadd dword ptr [ebx+8] \
    __asm fxch st(1) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+8] \
    __asm fstp dword ptr [eax+4]

// Compiler-generated pieces of the DrawContext static (init-table wrapper, constructor thunk, atexit
// registration, destructor thunk). Symbols: objdump -t.

// FUNCTION: RALLYTROPHY 0x459230
// SYMBOL: _$E21
typedef void Generated_459230();

// FUNCTION: RALLYTROPHY 0x459240
// SYMBOL: _$E18
typedef void Generated_459240();

// FUNCTION: RALLYTROPHY 0x459250
// SYMBOL: _$E20
typedef void Generated_459250();

// FUNCTION: RALLYTROPHY 0x459260
// SYMBOL: _$E19
typedef void Generated_459260();

// FUNCTION: RALLYTROPHY 0x459270
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// 2026-12-18 (iteration 267): the view is the Camera Car::DrawCar passes (was ViewManager*; only local / world are read). Old line:
#if 0
void Car::Draw459270(ViewManager* view, DrawContext* context)
#endif
void Car::Draw459270(Camera* view, DrawContext* context)
{
    if (!obj1bce4) {
        return;
    }
    EnvDevice* device = (EnvDevice*)g_renderDevice;
    int vx, vy, vw, vh;
    device->GetViewport(&vx, &vy, &vw, &vh);
    ((EnvDevice*)g_renderDevice)->BeginFrame();
    // 2026-12-15 (iteration 236): lv was a MirrorView and the view an EnvCamera: both are the Camera (local at 0x20, world at 0x60);
    // the composition 0x4b55e0 is SceneTransform::Multiply (was LightViewEnv::Concat) and b is a SceneTransform (was EnvBuf).
    Camera lv;
    const SceneTransform* frameSrc = &view->local;
    lv.fov = 1.5707964f;
    lv.nearPlane = 0.5f;
    lv.farPlane = 50.0f;
    lv.local = *frameSrc;
    lv.world = view->world;
    // 2026-12-24 (iteration 340): a reference to Car::body (the original reads it again), was a volatile read. Previous line: commit 2e8ec187.
    CarBody* const& body = this->body;
    Vec3 p;
    p.x = body->boundsA.a.x;
    p.y = body->boundsA.a.y;
    p.z = body->boundsA.a.z;
    p.x += body->boundsA.b.x;
    const float* trans = &body->position.x;
    const float* mat = body->local.m;
    p.y += mat[0x24];
    p.z += mat[0x25];
    const float* in = (const float*)&p;
    float* out = &lv.position.x;
    p.x *= 0.5f;
    p.y *= 0.5f;
    p.z *= 0.5f;
    ENV_TRANSFORM();
    s_context.ClearViews();
    FUN_0048e660_plain();
    Stage* stage = stageRef.stage;
    stage->CollectVisible(&lv, &s_context);
    MirrorContext* ctx = (MirrorContext*)&s_context;
    MirrorStage* ms = (MirrorStage*)stage;
    ctx->ambientR = ms->ambientR;
    ctx->ambientG = ms->ambientG;
    ctx->ambientB = ms->ambientB;
#if 0 // 2026-12-20 (iteration 282): 0x4b8310 is DrawContext::Slot1 (include/unk_4b7a40.h; MirrorContext's declaration retired). Old line (f3876b9):
    ctx->FUN_004b8310(0);
#endif
    s_context.UpdateWorldTransforms(0);
    int oldTarget = ((EnvDevice*)g_renderDevice)->GetRenderState(0xb);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetRenderState(0xb, 1);`: commit f85f30c).
    g_renderDevice->SetRenderState(0xb, 1);
    int count = 1;
    unsigned start = 0;
    int frame = unk1428;
    if (frame > 0) {
        count = 2;
        if (frame & 1) {
            start = 1;
        }
    }
    unk1428 = frame + 1;
    EnvTarget* target = (EnvTarget*)obj1bce4;
    if (target->cursor == 0) {
        target->cursor = 1;
        start = 0;
        count = 1;
    }
    for (unsigned face = start; face < 6; face += count) {
        ((EnvDevice*)g_renderDevice)->BeginFace((EnvTarget*)obj1bce4, face, 1, 1);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->Slot24(2);`: commit f85f30c).
        g_renderDevice->Clear(2);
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
        EnvMat m;
        SceneTransform b;
        // 2026-12-15 (iteration 219, EH findings C): the original's unwind map (tools/ehcheck.py) has no `pad` / `tmp` objects; its states 2 / 3 are fwd / up
        // (Vec3, constructed after Slot24: EnvVec was a trivial stand-in) before m (4) and b (5). pad and tmp are gone, the code is the same bytes.
#if 0
        Vec3 pad;
        Vec3 tmp; // fakematch: never read; stands in for the result local the original passed to CrossProduct (frame slot and unwind state)
#endif
        // 2026-12-15 (iteration 207): CrossProduct is the one declaration in include/cross_product.h (by value); the call
        // keeps its shape through the address of the returned temporary (VC6 accepts it); it was (&tmp, up, fwd) on an EnvVec overload.
        const Vec3* right = &(m.SetIdentity(), CrossProduct)(up, fwd);
        m.m[0] = right->x;
        m.m[1] = right->y;
        m.m[2] = right->z;
        m.m[4] = up.x;
        m.m[5] = up.y;
        m.m[6] = up.z;
        m.m[8] = fwd.x;
        m.m[9] = fwd.y;
        m.m[10] = fwd.z;
        b = *frameSrc;
        b.m[12] = lv.position.x;
        b.m[13] = lv.position.y;
        b.m[14] = lv.position.z;
        lv.local = *(SceneTransform*)m.m;
        lv.local.Multiply(&b);
        lv.world = lv.local;
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetMatrix(lv.world.m, 1);`: commit f85f30c).
        g_renderDevice->SetCameraMatrix(lv.world.m, 1);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetClear(lv.fov, 1.0f, lv.nearPlane, lv.farPlane, 1);`: commit f85f30c).
        g_renderDevice->SetPerspective(lv.fov, 1.0f, lv.nearPlane, lv.farPlane, 1);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetRenderState(0xd, 0);`: commit f85f30c).
        g_renderDevice->SetRenderState(0xd, 0);
        // 2026-12-19 (iteration 276): the RenderDevice (previous line `s_context.FUN_004b7c80((RaceDeviceSlots*)DAT_0056b0ac, &lv);`: commit bed2c18).
        s_context.CullViews(g_renderDevice, &lv);
        if (((EnvDevice*)g_renderDevice)->BeginScene()) {
            // 2026-12-19 (iteration 276): the RenderDevice (previous line `stage->RenderSky((RaceDeviceSlots*)DAT_0056b0ac, &lv);`: commit bed2c18).
            stage->RenderSky(g_renderDevice, &lv);
            // 2026-12-19 (iteration 276): the RenderDevice (previous line `s_context.FUN_004b8160((RaceDeviceSlots*)DAT_0056b0ac, &lv);`: commit bed2c18).
            s_context.DrawViews(g_renderDevice, &lv);
            ((EnvDevice*)g_renderDevice)->EndScene();
        }
    }
    ((EnvDevice*)g_renderDevice)->EndFrame();
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->SetRenderState(0xb, oldTarget);`: commit f85f30c).
    g_renderDevice->SetRenderState(0xb, oldTarget);
    ((MirrorDevice*)g_renderDevice)->SetViewport(vx, vy, vw, vh);
    // 2026-12-18 (iteration 267): DrawContext::StampVisible on the context (was the EnvContext view). Old line:
#if 0
    ((EnvContext*)context)->FUN_004b8340();
#endif
    context->StampVisible();
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x459860
// SYMBOL: _$E28
typedef void Generated_459860();

// FUNCTION: RALLYTROPHY 0x459880
// SYMBOL: _$E27
typedef void Generated_459880();

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
void FUN_0048e660_plain() {}
