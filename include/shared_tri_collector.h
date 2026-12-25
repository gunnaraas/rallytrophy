#ifndef SHARED_TRI_COLLECTOR_H
#define SHARED_TRI_COLLECTOR_H
// Formerly include/unk_40a850.h.
// Types for 0x40a850 (a "tumbling body" prop that collides with a list of cars). Layouts from pseudocode.
#include <vector>
#include "race.h"
#include "scene_object.h"
#include "shared_tri_collector_query.h"

// 2026-12-19 (iteration 274): U40A850Box is the body's ColHolder (include/unk_419f00.h): lo / hi are its SceneBounds box.a / box.b. Old text:
#if 0
struct U40A850Box {
    char unk0[4];
    float lo[3];                      // 0x04
    float hi[3];                      // 0x10
};
#endif
// 2026-12-15 (iteration 218): U40A850Body is the CarBody (include/unk_41b9e0.h; the tumbling prop's body is built by the same ctor 0x41bab0 as a car's): pos = position
// (0x14), mat = local (0x20), mass / invMass / inertia / vel / ang = angVel / force / force2 / torque2 / dt / centre as named, box = attach (ColHolder, 0x234: lo / hi at
// 0x04 / 0x10), contacts = elems (0x238), contactCount = d23c, maxImpact = d240 (0x240), hitPos / hitImpulse / hitNormal = d244 / g250 / g25c. Old text:
#if 0
struct U40A850Body {
    char unk0[0x14];
    float pos[3];                     // 0x14
    float mat[3][4];                  // 0x20 (rows 0x10 apart)
    char unk50[0x12c - 0x50];
    float mass;                       // 0x12c
    float invMass;                    // 0x130
    char unk134[0x15c - 0x134];
    float inertia[16];                // 0x15c: inertia matrix (4x4)
    char unk19c[0x1cc - 0x19c];
    float vel[3];                     // 0x1cc
    float ang[3];                     // 0x1d8
    float force[3];                   // 0x1e4
    char unk1f0[0x1fc - 0x1f0];
    ScenePoint force2;                // 0x1fc
    Vec3 torque2;                     // 0x208
    float dt;                         // 0x214
    char unk218[0x224 - 0x218];
    ScenePoint centre;                // 0x224
    char unk230[0x234 - 0x230];
    U40A850Box* box;                  // 0x234
    struct ImpContact* contacts;      // 0x238 (0x50-byte records)
    unsigned int contactCount;        // 0x23c
    float maxImpact;                  // 0x240
    float hitPos[3];                  // 0x244
    float hitImpulse[3];              // 0x250
    float hitNormal[3];               // 0x25c
    // 2026-12-19 (iteration 273): FUN_0041d7d0 / FUN_0041fc60 are CarBody::CollideWith(CarBody* other, int flag) / ResolveContacts(Car* car,
    // void* unused) (include/unk_41b9e0.h, iteration 272; same parameter types: U40A850Body is the CarBody, Step passes 0 for the car).
    int FUN_0041d7d0(U40A850Body* other, int flag);
    void FUN_0041c010();
    void FUN_0041fc60(void* stage, void* unused);
    int FUN_0041ca70(void* query, int flag);
    void FUN_0041ef60(void* stage, void* owner, int flag);
    void FUN_0041c540();
    void FUN_0041c220(float a, float b);
};
#endif
// 2026-12-19 (iteration 273): U40A850Prop is StageSign (include/unk_40a7b0.h; Fn = StageSign::Step) and its list / item / car views are the
// real RaceMode (0x58: SetRace's race; Accept = vtable slot 14 RaceMode::Slot14(Player*), items = m_players, whose out-of-line size()
// is 0x414460 = PlayerVector::Size), Player (car 0x28, state 0x40 = roundState, flag48 = flagged) and Car (body 0x24, hits / applied =
// stageRef.unk14f4 / applied at 0x14f4 / 0x14f8). Retired:
#if 0
struct U40A850Car {
    char unk0[0x24];
#if 0 // 2026-12-15 (iteration 218): the CarBody
    U40A850Body* body;                // 0x24
#endif
    class CarBody* body;              // 0x24
    char unk28[0x14f4 - 0x28];
    int hits;                         // 0x14f4
    int applied;                      // 0x14f8
};
struct U40A850Item {
    char unk0[0x28];
    U40A850Car* car;                  // 0x28
    char unk2c[0x40 - 0x2c];
    int state;                        // 0x40
    char unk44[4];
    int flag48;                       // 0x48
};
struct U40A850Vec {
    int unk0;
    U40A850Item** first;              // +4 from list base
    U40A850Item** last;
    int Size();                       // original: FUN_00414460
    U40A850Item* operator[](int i) { return first[i]; }
};
struct U40A850List {
    virtual void v0() {} virtual void v1() {} virtual void v2() {} virtual void v3() {}
    virtual void v4() {} virtual void v5() {} virtual void v6() {} virtual void v7() {}
    virtual void v8() {} virtual void v9() {} virtual void v10() {} virtual void v11() {}
    virtual void v12() {} virtual void v13() {}
    virtual int Accept(U40A850Item* it);  // 0x38
    U40A850Vec items;                 // 0x04
};
#endif
// The shared query object at 0x508298: a static data member (guarded destructor), defined in src/bink_video.cpp.
// 2026-12-19 (iteration 274): the query is the real TriCollector (include/unk_418570.h): the original's $E19 0x40a640 calls its constructor
// out of line (0x40b0f0: the vector's three zero words, limit = 0x11, i.e. TriCollector's inline constructor, which VC6 does not expand in a
// dynamic initialiser) and the atexit destructor 0x40a660 jumps to the shared out-of-line ~vector 0x401bb0. Old line:
#if 0
struct U40A850Pool { static U40A850Query Shared; };
#endif
// 2026-12-24 (iteration 348): was U40A850Pool (holder of the static TriCollector that StageSign::Step and the car bodies share (shared_tri_collector.h)). Previous lines: commit 136fa465.
struct SharedTriCollector { static TriCollector Shared; };
// 2026-12-19 (iteration 273): still a view: 0x4114c0 is Stage::CollectNearPoint(TriCollector*, S414Sphere*); the shared query is the
// U40A850Query stand-in of TriCollector (same layout, its out-of-line ctor 0x40b0f0 sets limit = 0x11) and the sphere StageSign::Step's USph.
// 2026-12-19 (iteration 274): retired: StageSign::Step calls Stage::CollectNearPoint(TriCollector*, SceneSphere*) on its stage (the query is
// the TriCollector above, the sphere the SceneSphere: S414Sphere retired, include/unk_414330.h). Old line:
#if 0
struct U40A850Stage { void Collect(U40A850Query* q, float* sphere); }; // 0x4114c0
#endif
#if 0 // 2026-12-19 (iteration 273): StageSign (include/unk_40a7b0.h), see above
struct U40A850Prop {
    char unk0[0x4c];
    float k;                          // 0x4c
#if 0 // 2026-12-15 (iteration 218): the CarBody
    U40A850Body* body;                // 0x50
#endif
    class CarBody* body;              // 0x50
    int active;                       // 0x54
    U40A850List* list;                // 0x58
    U40A850Stage* stage;              // 0x5c
    int unk60;
    int time;                         // 0x64
    void Fn(int dt);                  // original: FUN_0040a850
};
#endif
#endif
