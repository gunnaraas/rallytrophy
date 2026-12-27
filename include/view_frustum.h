#ifndef VIEW_FRUSTUM_H
#define VIEW_FRUSTUM_H
// The view frustum (0x4ba620-0x4bad30, src/view_frustum.cpp), used by SkidMarks::Render, the mirror and
// DrawContext::CullViews.
#include "scene_object.h"

// One clip plane (normal and distance, 0x10 bytes). The ViewFrustum constructor / destructor (0x4653f0 / 0x465460,
// src/car_mirror.cpp) run the EH vector iterators over the two 6-plane arrays with the shared empty constructor /
// destructor 0x490ad0 / 0x402c90, so the plane is a class with an empty constructor and destructor.
struct FrustumPlane {
    FrustumPlane() {}
    ~FrustumPlane() {}
    Vec3 normal;                 // 0x00
    float d;                           // 0x0c
};

class RenderDevice;
class ViewFrustum {
public:
    // Both written out: they stand behind the ctype guard of src/car_mirror.cpp, where VC6 puts explicit inline members.
    ViewFrustum() {}                   // 0x4653f0
    ~ViewFrustum() {}                  // 0x465460
    void Init(RenderDevice* device);                             // original: FUN_004ba620
    int TestSphere(const SceneBounds* b, const float* m);        // original: FUN_004ba830
    int TestBounds(const SceneBounds* b);                        // original: FUN_004ba9d0
    int TestTreeBounds(const SceneBounds* b);                    // original: FUN_004bab80
    int TestSphereMargin(const SceneBounds* b, const float* m, float margin); // original: FUN_004bad30
    FrustumPlane planes[6];            // 0x00 the clip planes: normal, distance (Init scales the normal by it)
    FrustumPlane worldPlanes[6];       // 0x60 the planes transformed by the camera: normal, distance
    const float* camera;               // 0xc0 the device's camera matrix (RenderDevice::GetCameraToWorldMatrix)
    float radius;                      // 0xc4
    float nearD;                       // 0xc8
    float farD;                        // 0xcc
    int cornerIndex[18];               // 0xd0
};

#endif
