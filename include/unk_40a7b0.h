#ifndef UNK_40A7B0_H
#define UNK_40A7B0_H
// Types for 0x40a7b0-0x40b4e0 helpers (layouts inferred from pseudocode).
#include "scene_object.h"
struct U40Mat4 { float m[16]; };
struct U40Vec3 {
    float x, y, z;
    U40Vec3& operator=(const U40Vec3& o) { x = o.x; y = o.y; z = o.z; return *this; }
};
// 2026-12-15 (iteration 240): U40A7B0Target is the CarBody (include/unk_41b9e0.h): pos / mat are SceneNode::position / local and Refresh
// 0x41be00 is CarBody::Reset; the Stage constructor news the CarBody of each sign and checkpoint into U40A7B0Owner::m_target. Old text:
#if 0
struct U40A7B0Target {
    virtual ~U40A7B0Target() {}
    // fakematch: 2026-12-15 (iteration 219): the 0x10 unknown bytes as typed words (the symbol count before LoadConfig 0x411600 decides its tie, NOTES 199):
    // 2026-12-15 (iteration 232): the word split is withdrawn (no reader; it was chosen for the count): the residue it held is now settled by
    // the PlainMat4 retirement and the RawMatrix / SceneTransform merge (NOTES iteration 232). Old lines:
#if 0
    int unk04, unk08, unk0c;
    short unk10, unk12;
#endif
    char pad[0x10];                    // 0x04: unknown
    // 2026-12-15 (iteration 219): ScenePoint / SceneTransform like the owner's members (the owner's pos/mat copy into these):
#if 0
    U40Vec3 pos;                // 0x14
    U40Mat4 mat;                 // 0x20
#endif
    ScenePoint pos;             // 0x14
    SceneTransform mat;          // 0x20
    void Refresh(); // original: FUN_0041be00
};
#endif
class CarBody;
struct U40Empty { ~U40Empty() {} };
// 2026-12-15 (iteration 219, EH findings B): the owner's pos/mat are ScenePoint / SceneTransform: the original's unwind states 0/1
// destroy the members at this+0 and this+0xc with empty destructors (folded to 0x402c90). The old declarations:
#if 0
struct U40A7B0Owner {
    U40Vec3 pos;
    U40Mat4 mat;                 // 0x0c
#endif
struct U40A7B0Owner {
    ScenePoint pos;
    SceneTransform mat;          // 0x0c
    // fakematch: 2026-12-15 (iteration 219): the two words at 0x4c as typed members (symbol count, NOTES 199); old line:
    // char pad1[0x50 - 0x4c];
    // 2026-12-15 (iteration 232): the two words are withdrawn (no reader; chosen for the count, see U40A7B0Target above). Old line:
    // short unk4c, unk4e;
    // 2026-12-15 (iteration 240): the Stage constructor stores 1.45 here for its signs and checkpoints (was StSign::f4c, include/unk_40c9b0.h),
    // the constructor 0x40a680 clears it; the body at 0x50 is the CarBody. Old lines:
#if 0
    char pad1[0x50 - 0x4c];            // 0x4c: unknown
    U40A7B0Target* m_target;     // 0x50
#endif
    float unk4c;                 // 0x4c
    CarBody* m_target;           // 0x50
    int m_54, m_58, m_5c, m_60, m_64;
#if 0
    U40Empty m_unw;
    U40Empty m_unw2;
#endif
    U40A7B0Owner();              // original: FUN_0040a680 (2026-12-15, iteration 240: was SceneXform::SceneXform, include/unk_409690.h)
    ~U40A7B0Owner();             // original: FUN_0040a7b0
    void Sync();                 // original: FUN_0040a7f0
    void Set58(int a, int b);    // original: FUN_0040a830
};
struct U40B4Elem4 { int v; U40B4Elem4(); ~U40B4Elem4(); };
struct U40B4Elem8 { int v[2]; U40B4Elem8(); ~U40B4Elem8(); };
struct U40B480 {
    char slot[4];
    // 2026-12-15 (iteration 219): the original's states 0/1 destroy empty-destructor members at this+0x14 and this+0x20 (12 bytes apart).
#if 0
    U40Empty m_unw;
    U40Empty m_unw2;
#endif
    int unk04, unk08, unk0c, unk10;   // 0x04 (was `char pad4[0x14 - 4];`)
    ScenePoint m_unw;            // 0x14
    ScenePoint m_unw2;           // 0x20
    ~U40B480(); // original: FUN_0040b480
};
struct U40B4E0 {
    U40B4Elem4 e4[4];  // v = -1 after ctor
    U40B4Elem8 e8[16];
    U40B4E0();  // original: FUN_0040b4e0
    void Init(); // original: FUN_0040b560
};
#endif
