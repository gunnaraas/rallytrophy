/* Car environment-map draw (0x459230-0x45988f, stub 0x459860). Map: analysis/range-4563e0.md section 4.
 * Include after race.h, rallytrophy.h and car_mirror.h (MirrorView, MirrorContext, MirrorStage).
 */
// Formerly include/unk_459230.h.
#ifndef CAR_ENVIRONMENT_MAP_H
#define CAR_ENVIRONMENT_MAP_H

// 2026-12-15 (iteration 236): EnvBuf is SceneTransform (16 floats, empty ctor / dtor). Old text:
#if 0
// A 16-float local with an empty constructor and destructor (it only owns an unwind entry).
struct EnvBuf {
    float m[16];
    EnvBuf() {}
    ~EnvBuf() {}
};
#endif

// 2026-12-24 (iteration 341): EnvDevice was the RenderDevice (include/rallytrophy.h). Previous lines: commit 14e29c31.

// 2026-12-24 (iteration 341): EnvCar, EnvBody and EnvTarget were the Car, its CarBody and the Texture Car::cubeMap. Previous lines: commit 14e29c31.

// A 4x4 matrix local that starts as the identity (empty destructor: it owns an unwind entry).
struct EnvMat {
    float m[16];
    EnvMat() {}
    void SetIdentity()
    {
        m[2] = 0.0f; m[1] = 0.0f; m[6] = 0.0f; m[4] = 0.0f;
        m[9] = 0.0f; m[8] = 0.0f; m[10] = 1.0f; m[5] = 1.0f;
        m[0] = 1.0f;
        m[3] = 0.0f; m[7] = 0.0f; m[11] = 0.0f;
        m[14] = 0.0f; m[13] = 0.0f; m[12] = 0.0f; m[15] = 1.0f;
    }
    ~EnvMat() {}
};

// 2026-12-15 (iteration 236): EnvCamera is the Camera (SceneNode::local / world). Old text:
#if 0
// The camera argument: the two matrices at +0x20 and +0x60.
struct EnvCamera {
    BYTE unk0[0x20];
    EnvBlock frame;                    // 0x20
    EnvBlock view;                     // 0x60
};
#endif

// 2026-12-18 (iteration 267): retired: the context is the DrawContext and 0x4b8340 its StampVisible (include/unk_481390.h). Old text:
#if 0
// The second argument: a draw context whose entries get their +0x10 field reset (0x4b8340).
struct EnvContext {
    void FUN_004b8340();               // 0x4b8340
};
#endif

// 2026-12-15 (iteration 236): LightViewEnv is the camera's SceneTransform (Concat = SceneTransform::Multiply 0x4b55e0). Old text:
#if 0
// ViewMat composition 0x4b55e0 (thiscall, ret 4).
class LightViewEnv {
public:
    float m[16];
    void Concat(const EnvBlock& other);  // 0x4b55e0
};
#endif

// 2026-12-15 (iteration 207): CrossProduct is the one in include/cross_product.h; this EnvVec view of it
// (Vec3* CrossProduct(Vec3* result, const EnvVec& a, const EnvVec& b), cdecl, returns its first argument) is gone.
#include "cross_product.h"
#if 0 // 2026-12-15 (iteration 207): superseded, kept for its comment
Vec3* CrossProduct(Vec3* result, const EnvVec& a, const EnvVec& b); // cross product a x b (cdecl; returns its first argument)
#endif

#endif
