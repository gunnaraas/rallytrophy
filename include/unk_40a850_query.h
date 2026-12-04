// Query object shared by the prop collision code (ctor 0x40b0f0, defined in src/unk_40a7b0.cpp).
#ifndef UNK_40A850_QUERY_H
#define UNK_40A850_QUERY_H
#include <vector>
#include "unk_481390.h"

// ~vector stays a call (0x401bb0).
struct QueryPtrVec : PlayerVector { ~QueryPtrVec(); };
struct U40A850Query {
    U40A850Query();                   // original: FUN_0040b0f0
    QueryPtrVec v;                    // 0x00
    char unk10[4];
    float minX, minY, minZ;           // 0x14
    float maxX, maxY, maxZ;           // 0x20
    void* sphere;                     // 0x2c
    int mode;                         // 0x30
};
#endif
