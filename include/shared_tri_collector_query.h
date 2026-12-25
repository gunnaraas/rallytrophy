// Query object shared by the prop collision code (ctor 0x40b0f0, defined in src/unk_40a7b0.cpp).
// Formerly include/unk_40a850_query.h.
#ifndef SHARED_TRI_COLLECTOR_QUERY_H
#define SHARED_TRI_COLLECTOR_QUERY_H
#include <vector>
#include "race.h"

// 2026-12-19 (iteration 274): retired: the shared query U40A850Pool::Shared is the real TriCollector (include/unk_418570.h; 0x40b0f0 is its
// inline constructor emitted out of line for the dynamic initialiser, the atexit destructor jumps to the shared ~vector 0x401bb0 as
// QueryPtrVec's did; $E19 / 0x40b0f0 and Step's query stores identical). Old text:
#if 0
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
#endif
