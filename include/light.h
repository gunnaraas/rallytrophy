#pragma once
// Formerly include/unk_4ba440.h.
// Range 0x4ba440-0x4bb240: shadow caster hierarchy, view frustum, dynamic mesh, stage animator base.
#include <string>
#include "scene_object.h"
#include "mesh_chunk.h"

// ShadowCaster hierarchy (SceneNode + 0x54 bytes, vtables 0x4e2a28 / 0x4e2a4c / 0x4e2a70).
// Three members with empty destructors (unwind states 1-3 of the ctor: this+0x128, +0x138, +0x148).
// 2026-12-24 (iteration 342): these are the lights, no shadow casters: from 0x124 on the kind and the fields of a D3DLIGHT8.
struct LightColor4 { float v[4]; float& operator[](int i) { return v[i]; } ~LightColor4() {} };
class Light : public SceneNode {
public:
    Light();                    // original: FUN_004ba440
    void Reset();                      // original: FUN_004ba4a0
    // 2026-12-24 (iteration 348): inline: 0x4ba5f0 stands behind the guard of light.cpp, and the three vtables share one deleting destructor (0x4ba600).
    virtual ~Light() {}                // 0x4ba5f0
    int kind;                          // 0x124
    // 2026-12-23 (iteration 323): was `ShadowVec4 q128;` (commit 1a3dffb7); the Stage copies its light colour here as one Vec3.
    Vec3 color;                        // 0x128
    float colorAlpha;                  // 0x134
    LightColor4 specular;               // 0x138
    LightColor4 ambient;                // 0x148
    float range, falloff, attenuation0, attenuation1, attenuation2, theta, phi, intensity;
};
class DirectionalLight : public Light {
public:
    DirectionalLight();                   // original: FUN_004ba580
};
class SpotLight : public Light {
public:
    SpotLight();                    // original: FUN_004ba5a0
};

// 2026-12-20 (iteration 283): ViewFrustum::Init takes the RenderDevice (include/rallytrophy.h: SetupFrustum 0xd0, GetMatrixB 0xe8);
// FrustumDevice was its view. Old lines (6fad110):
#if 0
// Render device vtable slots used by the frustum (0xd0 and 0xe8).
class FrustumDevice {
public:
    virtual void V00();
    virtual void V01();
    virtual void V02();
    virtual void V03();
    virtual void V04();
    virtual void V05();
    virtual void V06();
    virtual void V07();
    virtual void V08();
    virtual void V09();
    virtual void V0a();
    virtual void V0b();
    virtual void V0c();
    virtual void V0d();
    virtual void V0e();
    virtual void V0f();
    virtual void V10();
    virtual void V11();
    virtual void V12();
    virtual void V13();
    virtual void V14();
    virtual void V15();
    virtual void V16();
    virtual void V17();
    virtual void V18();
    virtual void V19();
    virtual void V1a();
    virtual void V1b();
    virtual void V1c();
    virtual void V1d();
    virtual void V1e();
    virtual void V1f();
    virtual void V20();
    virtual void V21();
    virtual void V22();
    virtual void V23();
    virtual void V24();
    virtual void V25();
    virtual void V26();
    virtual void V27();
    virtual void V28();
    virtual void V29();
    virtual void V2a();
    virtual void V2b();
    virtual void V2c();
    virtual void V2d();
    virtual void V2e();
    virtual void V2f();
    virtual void V30();
    virtual void V31();
    virtual void V32();
    virtual void V33();
    virtual void SetupFrustum(class ViewFrustum* f);   // slot 0xd0
    virtual void W00();
    virtual void W01();
    virtual void W02();
    virtual void W03();
    virtual void W04();
    virtual float* GetCameraMatrix();                  // slot 0xe8
};
#endif

// 2026-12-20 (iteration 283): the class is in include/view_frustum.h (FrustumPlane planes, RenderDevice parameter); SkidFrustum
// (include/unk_4741a0.h), DrawFrustum (include/unk_4b7a40.h) and MirrorFrustum (include/unk_464ab0.h) were per-file views of it.
// Old lines (6fad110):
#if 0
class ViewFrustum {
public:
    void Init(FrustumDevice* device);                            // original: FUN_004ba620
    int TestSphere(const SceneBounds* b, const float* m);        // original: FUN_004ba830
    int TestBounds(const SceneBounds* b);                        // original: FUN_004ba9d0
    int TestBoundsB(const SceneBounds* b);                       // original: FUN_004bab80
    int TestSphereMargin(const SceneBounds* b, const float* m, float margin); // original: FUN_004bad30
    float planes[24];                  // 0x00 normal.xyz, scale at +0xc
    float tplanes[24];                 // 0x60 transformed normal.xyz, d at +0xc
    float* camera;                     // 0xc0
    float radius;                      // 0xc4
    float nearD;                       // 0xc8
    float farD;                        // 0xcc
    int idx[18];                       // 0xd0
};
#endif
#include "view_frustum.h"

// DynamicMesh: include/dynamic_mesh.h (2026-12-14, iteration 175).

// 2026-12-14 (iteration 189): this was StageAnimatorBase (ctor FUN_004bb130, id = -1 at +4); it is StageAnimator, see stage_animator.h.
#include "stage_animator.h"

struct SegmentInfo {
    float diff[3];                     // 0x00
    float start[3];                    // 0x0c
    float end[3];                      // 0x18
    float dir[3];                      // 0x24 (normalized b-a)
    float dist;                        // 0x30
    float len;                         // 0x34
    void Update();                                  // original: FUN_004bb170
};
// The global at 0x581de8: its constructor (0x490ad0) and destructor (0x402c90) are empty and out of line. Locals of
// SegmentInfo stay plain, so the constructor and destructor live on this derived type.
struct SegmentInfoGlobal : SegmentInfo {
    SegmentInfoGlobal();
    ~SegmentInfoGlobal();
};
