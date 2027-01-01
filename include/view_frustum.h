#ifndef VIEW_FRUSTUM_H
#define VIEW_FRUSTUM_H
// ViewFrustum, the view frustum (src/view_frustum.cpp), used by SkidMarks::Render, the mirror and
// DrawContext::CullViews.
#include "scene_object.h"

// One clip plane (0x10 bytes). The empty constructor and destructor must stay for the match.
struct FrustumPlane {
    FrustumPlane() {}
    ~FrustumPlane() {}
    Vec3 normal;                 // 0x00
    float d;                           // 0x0c
};

class RenderDevice;
class ViewFrustum {
public:
    // Both must stay written out for the match.

    ViewFrustum() {}                   // 0x4653f0
    ~ViewFrustum() {}                  // 0x465460
    void Init(RenderDevice* device);                             // 0x4ba620: the planes from the device's projection
                                                                 // and camera
    int TestSphere(const SceneBounds* b, const float* m);        // 0x4ba830: the bounding sphere moved by m; 0 =
                                                                 // outside
    int TestBounds(const SceneBounds* b);                        // 0x4ba9d0: bounds in world coordinates; 0 = outside
    int TestTreeBounds(const SceneBounds* b);                    // 0x4bab80: the box when flag 2 is set, else the
                                                                 // sphere; 0 = outside
    int TestSphereMargin(const SceneBounds* b, const float* m, float margin); // 0x4bad30: as TestSphere with the radius
                                                                              // enlarged by margin
    FrustumPlane planes[6];            // 0x00 the clip planes: normal, distance (Init scales the normal by it)
    FrustumPlane worldPlanes[6];       // 0x60 the planes transformed by the camera: normal, distance
    const float* camera;               // 0xc0 the device's camera matrix (RenderDevice::GetCameraToWorldMatrix)
    float radius;                      // 0xc4
    float nearD;                       // 0xc8
    float farD;                        // 0xcc
    int cornerIndex[18];               // 0xd0
};

#endif
