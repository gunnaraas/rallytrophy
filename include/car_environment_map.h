/* Car environment-map draw (0x459230-0x45988f, stub 0x459860). Map: analysis/range-4563e0.md section 4.
 * Include after race.h, rallytrophy.h and car_mirror.h (MirrorView, MirrorContext, MirrorStage).
 */
// Formerly include/unk_459230.h.
#ifndef CAR_ENVIRONMENT_MAP_H
#define CAR_ENVIRONMENT_MAP_H

// 2026-12-15 (iteration 236): EnvBuf is SceneTransform (16 floats, empty ctor / dtor).

// 2026-12-24 (iteration 341): EnvDevice was the RenderDevice (include/rallytrophy.h). Previous lines: commit 14e29c31.

// 2026-12-24 (iteration 341): EnvCar, EnvBody and EnvTarget were the Car, its CarBody and the Texture Car::cubeMap. Previous lines: commit 14e29c31.

// A 4x4 matrix local that starts as the identity (empty destructor: it owns an unwind entry).
// 2026-12-25 (iteration 355): EnvMat was the SceneTransform. Previous lines: commit de751bd2.

// 2026-12-15 (iteration 236): EnvCamera is the Camera (SceneNode::local / world).

// 2026-12-18 (iteration 267): retired: the context is the DrawContext and 0x4b8340 its StampVisible (include/unk_481390.h).

// 2026-12-15 (iteration 236): LightViewEnv is the camera's SceneTransform (Concat = SceneTransform::Multiply 0x4b55e0).

// 2026-12-15 (iteration 207): CrossProduct is the one in include/cross_product.h; this EnvVec view of it
// (Vec3* CrossProduct(Vec3* result, const EnvVec& a, const EnvVec& b), cdecl, returns its first argument) is gone.
#include "cross_product.h"

#endif
