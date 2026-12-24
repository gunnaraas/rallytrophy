/* Rear-view mirror (0x464ab0-0x4653ef, stub 0x4653c0; SkidFrustum ctor/dtor 0x4653f0/0x465460).
 * Map: analysis/range-4649f0.md section 1. Include after unk_481390.h and rallytrophy.h (and
 * unk_469630.h / unk_4741a0.h for CanSee and the frustum static).
 * The Car members read their fields through MirrorCar (Car itself is not restructured). */
#ifndef UNK_464AB0_H
#define UNK_464AB0_H

extern int g_mirrorEnabled;               // mirror enabled (option) [0x501308]

// 2026-12-15 (iteration 218): MirrorBody is the CarBody (include/unk_41b9e0.h): axisX / axisY / axisZ = local rows 0 / 1 / 2 (0x20 / 0x30 / 0x40), m0 / m1 / m2 = world
// rows (0x60 / 0x70 / 0x80), unka4 = world.m[17], eyeBlendY / frontZ = boundsA.b.y / .z (0xb0 / 0xb4), centre = boundsA.c (0xb8). Old text:
#if 0
// The Car body as the mirror camera reads it (Car+0x24).
struct MirrorBody {
    BYTE unk0[0x20];
    float axisX[3];                     // 0x20 (guess: local right axis)
    float unk2c;
    float axisY[3];                     // 0x30 (guess: local up axis)
    float unk3c;
    Vec3 axisZ;                         // 0x40 (negated into the view) (guess: local forward axis)
    BYTE unk4c[0x60 - 0x4c];
    float m0[3];                       // 0x60: matrix rows (stride 0x10), translation at 0x90
    float unk6c;
    float m1[3];                       // 0x70
    float unk7c;
    Vec3 m2;                           // 0x80 (negated into the view)
    BYTE unk8c[0xa4 - 0x8c];
    float unka4;                       // 0xa4
    BYTE unka8[0xb0 - 0xa8];
    float eyeBlendY;                       // 0xb0 (blended 0.85 with m0[17] into eye.y)
    float frontZ;                      // 0xb4 (front z offset, as Car::UpdateLights reads it)
    Vec3 centre;                        // 0xb8 (guess: reference position, eye x/y/z source)
};

#endif
// The Stage fields copied into the draw context (Car+0x14fc).
struct MirrorStage {
    BYTE unk0[0x1a4];
    int fogMode;                       // 0x1a4
    int fogColor;                      // 0x1a8
    int fogNear;                       // 0x1ac
    int fogFar;                        // 0x1b0
    float fogDensity;                  // 0x1b4 (copied through the FPU)
    BYTE unk1b8[0x1c4 - 0x1b8];
    int ambientR;                      // 0x1c4
    int ambientG;                      // 0x1c8
    int ambientB;                      // 0x1cc
};

// The Car as the mirror code sees it.
struct MirrorCar {
    BYTE unk0[0x24];
#if 0 // 2026-12-15 (iteration 218): the CarBody
    MirrorBody* body;                  // 0x24
#endif
    class CarBody* body;               // 0x24
    BYTE unk28[0x14fc - 0x28];
    Stage* stage;                      // 0x14fc
#if 0 // 2026-12-20 (iteration 282): Car::CanSee (include/unk_45e480.h). Old line (f3876b9):
    int CanSee(struct MirrorObject* object); // 0x464ea0 (declared as CarRenderView::CanSee elsewhere)
#endif
};

// MirrorView (the view helper static at 0x509080, 0x1cc bytes) moved to include/unk_481390.h: ViewManager derives from it.

// The draw context static at 0x509250 (DrawContext, 0x194 bytes) as the mirror fills it, plus the
// method 0x4b8310 that DrawContext does not declare.
// 2026-12-20 (iteration 282): DrawContext declares 0x4b8310 (Slot1, the view broadcast to its roots); the method is retired here.
struct MirrorContext {
    BYTE unk0[0x124];
#if 0 // 2026-12-18 (iteration 266): NodeArray (the DrawContext's scene roots). Old line:
    ViewArray views;                   // 0x124
#endif
    NodeArray roots;                   // 0x124
    BYTE unk138[0x174 - 0x138];
    int fogColor;                      // 0x174
    int fogNear;  // 0x178
    int fogFar;  // 0x17c
    float fogDensity;  // 0x180
    int fogMode;  // 0x184
    int ambientR;  // 0x188
    int ambientG;  // 0x18c
    int ambientB;  // 0x190
#if 0 // 2026-12-20 (iteration 282): 0x4b8310 is DrawContext::Slot1(void* view) (include/unk_4b7a40.h, src/unk_4b7a40.cpp); the callers call it on
// the DrawContext statics. Old line (f3876b9):
    void FUN_004b8310(int arg);        // 0x4b8310
#endif
};

// 2026-12-20 (iteration 283): the frustum static at 0x508f68 is ViewFrustum (include/view_frustum.h); MirrorFrustum was its view.
// Old lines (6fad110):
#if 0
// The frustum static at 0x508f68 with the sphere test 0x4ba830 (SkidFrustum declares 0x4ba9d0 only).
struct MirrorFrustum {
#if 0 // 2026-12-20 (iteration 282): the sphere is the node's SceneBounds (ViewFrustum::TestSphere's parameter). Old line (f3876b9):
    int TestSphere(const float* sphere, const float* matrix); // 0x4ba830
#endif
    int TestSphere(const SceneBounds* bounds, const float* matrix); // 0x4ba830
};
#endif

// 2026-12-20 (iteration 282): MirrorObject is the SceneNode (flags, world, boundsA); Car::CanSee reads the CarBody. Old text (f3876b9):
#if 0
// A scene object as the visibility test reads it: flags at +0xc, matrix at +0x60, sphere at +0xa0.
struct MirrorObject {
    BYTE unk0[0xc];
    BYTE flags;                        // 0x0c
    BYTE unkd[0x60 - 0xd];
    float matrix[16];                  // 0x60
    float sphere[4];                   // 0xa0
};
#endif

// The renderer's viewport slots (0x38 set, 0x3c get), which RaceDeviceSlots leaves as filler.
#define MIRROR_SLOT(n) virtual void slot##n();
class MirrorDevice {
public:
    MIRROR_SLOT(0)
    MIRROR_SLOT(1)
    MIRROR_SLOT(2)
    MIRROR_SLOT(3)
    MIRROR_SLOT(4)
    MIRROR_SLOT(5)
    MIRROR_SLOT(6)
    MIRROR_SLOT(7)
    MIRROR_SLOT(8)
    MIRROR_SLOT(9)
    MIRROR_SLOT(10)
    MIRROR_SLOT(11)
    MIRROR_SLOT(12)
    MIRROR_SLOT(13)
    virtual void SetViewport(int x, int y, int w, int h);          // 0x38
    virtual void GetViewport(int* x, int* y, int* w, int* h);      // 0x3c
};
#undef MIRROR_SLOT

// 2026-12-15 (iteration 211): MirrorCar stays. CarBody::boxC (0xb8) and box/boxB are IV (plain floats) and rot/world are Mat4/PlainMat4 where
// MirrorBody reads Vec3 at 0xb8, 0x40 and 0x80 (`Vec3 eye = body->centre`, `-body->axisZ` is the out-of-line Vec3::operator-() 0x4203b0);
// a CarBody spelling needs those members as Vec3 or a copy. MirrorCar::CanSee (0x464ea0) is a method with no Car data access that Car
// does not declare (unk_469630.h calls it as CarRenderView::CanSee).
// 2026-12-15 (iteration 218): MirrorBody is retired (the CarBody, see above). MirrorCar itself stays for CanSee 0x464ea0, which a plain Car does not declare.
#endif
