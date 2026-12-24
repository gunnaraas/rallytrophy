#ifndef UNK_4B5140_H
#define UNK_4B5140_H
#include "unk_41b9e0.h"
// The network header uses CarBody for a separate partial class view.
#define CarBody NetworkCarBody
#include "unk_41c390.h"
#undef CarBody
#include "unk_47c460.h"
#include "unk_46c2c0.h"
#include "unk_4b9d30.h"
// Additional matrix entry points not declared on the existing matrix aliases.
struct BasisMatrix : SceneTransform {
    BasisMatrix(const Vec3& a, const Vec3& b, const Vec3& c); // 0x4b5430
    ~BasisMatrix() {}                  // 0x402c90 (folded empty destructor)
    static BasisMatrix identity;       // 0x57b980

};
#endif
