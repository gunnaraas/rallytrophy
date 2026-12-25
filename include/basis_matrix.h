// BasisMatrix: a matrix built from its three axes, and the shared identity (src/scene_transform.cpp).
// 2026-12-24 (iteration 340): moved here from include/unk_4b5140.h for the race modes, which read the identity as `BYTE g_identityMatrix[]`.
#ifndef BASIS_MATRIX_H
#define BASIS_MATRIX_H
#include "scene_object.h"
struct BasisMatrix : SceneTransform {
    BasisMatrix(const Vec3& a, const Vec3& b, const Vec3& c); // 0x4b5430
    ~BasisMatrix() {}                  // 0x402c90 (folded empty destructor)
    static BasisMatrix identity;       // 0x57b980 (g_identityMatrix in analysis/globals.csv)
};
#endif
