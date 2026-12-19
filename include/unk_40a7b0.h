#ifndef UNK_40A7B0_H
#define UNK_40A7B0_H
// Types for 0x40a7b0-0x40b4e0 helpers (layouts inferred from pseudocode).
#include "scene_object.h"
// 2026-12-19 (iteration 274): retired, unused: U40Mat4 / U40Vec3 appear only in the `#if 0` blocks below (the owner's pos / mat are
// ScenePoint / SceneTransform since iteration 219). fakematch: retired here to settle the symbol-count tie of LoadConfig 0x411600 moved by
// this round's header steps (S414Sphere retired, SceneSphere::Contains; NOTES iteration 274). Old text:
#if 0
struct U40Mat4 { float m[16]; };
struct U40Vec3 {
    float x, y, z;
    U40Vec3& operator=(const U40Vec3& o) { x = o.x; y = o.y; z = o.z; return *this; }
};
#endif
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
class RaceMode;
class Stage;
struct U40Empty { ~U40Empty() {} };
// 2026-12-15 (iteration 219, EH findings B): the owner's pos/mat are ScenePoint / SceneTransform: the original's unwind states 0/1
// destroy the members at this+0 and this+0xc with empty destructors (folded to 0x402c90). The old declarations:
#if 0
struct U40A7B0Owner {
    U40Vec3 pos;
    U40Mat4 mat;                 // 0x0c
#endif
// 2026-12-19 (iteration 273): U40A7B0Owner is StageSign: a knockable stage prop. The Stage constructor 0x40c9b0 builds one for each
// "sign_" (CarBody of 150, box 250 x 200 x 250) and each "checkpoint" (25, 100 x 100 x 100) scene object of the stage model and keeps it in
// Stage::signs; Stage::SyncElements / SetRace / StepElements call Sync / SetRace / Step on each, Stage::CollectHandles draws its body.
// Step 0x40a850 (the former U40A850Prop::Fn view, include/unk_40a850.h) is its physics step. Old line:
#if 0
struct U40A7B0Owner {
#endif
struct StageSign {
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
    // 2026-12-19 (iteration 273): named from Step 0x40a850 (the U40A850Prop view's k / body / active / list / stage / time) and SetRace. Old lines:
#if 0
    float unk4c;                 // 0x4c
    CarBody* m_target;           // 0x50
    int m_54, m_58, m_5c, m_60, m_64;
#endif
    float drag;                  // 0x4c: drag factor (1.45 from the Stage constructor): Step adds -(speed^2 * drag) along the velocity
    CarBody* body;               // 0x50: the rigid body (Stage::CollectHandles draws it)
    int active;                  // 0x54: awake: set by a car hit, cleared once settled or after 30 s
    RaceMode* race;              // 0x58: the race whose players' cars Step tests (SetRace)
    Stage* stage;                // 0x5c: the stage (SetRace; Step collects its collision meshes around the body)
    int m_60;                    // 0x60: cleared by Sync, not read by Step
    int time;                    // 0x64: ms since the last hit
#if 0
    U40Empty m_unw;
    U40Empty m_unw2;
#endif
    // 2026-12-19 (iteration 273): the class rename and Set58 -> SetRace (Stage::SetRace passes the race and itself). Old lines:
#if 0
    U40A7B0Owner();              // original: FUN_0040a680 (2026-12-15, iteration 240: was SceneXform::SceneXform, include/unk_409690.h)
    ~U40A7B0Owner();             // original: FUN_0040a7b0
    void Sync();                 // original: FUN_0040a7f0
    void Set58(int a, int b);    // original: FUN_0040a830
#endif
    StageSign();                 // original: FUN_0040a680 (2026-12-15, iteration 240: was SceneXform::SceneXform, include/unk_409690.h)
    ~StageSign();                // original: FUN_0040a7b0
    void Sync();                 // original: FUN_0040a7f0
    void SetRace(RaceMode* race, Stage* stage); // original: FUN_0040a830
    void Step(int dt);           // original: FUN_0040a850 (was U40A850Prop::Fn)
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
