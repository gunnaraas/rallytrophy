#ifndef UNK_411170_H
#define UNK_411170_H
// Race scene (original class unknown) methods at 0x411170-0x411520. Layouts from pseudocode.
#include <vector>
#include "unk_40a7b0.h"
#include "unk_40b560.h"
#include "unk_468c40.h"
#include "unk_418570.h" // 2026-12-15 (iteration 233): TriCollector / TriMesh (RaceScene::CollectNearPoint / CollectInSphere)

// 2026-12-15 (iteration 234): RaceScene is the Stage (include/stage.h; its methods are Stage members in src/unk_411170.cpp). Its member
// views are retired with it: S6Sky = Sky (unk_4758b0.h), S6Device = RaceDeviceSlots, S6Object = SceneNode (Stage::obj18), S6Hook =
// WeatherEffect (Stage::obj6b0), S6View = ViewManager, S6Handle = MeshSet (Stage::owned13a4, `owner` at +0xc), S6Ctx = DrawContext,
// S6Pos / S6Sphere = S414Sphere (unk_414330.h), S6Elem = U40A850Prop (unk_40a850.h). S6Item / S6Inner / S6Cell stay (views of the cell's
// collision item, TimedLists and StageLoader; see NOTES iteration 234). Old text:
#if 0
class SkyDevice;
class Camera;
class DrawContext;
struct S6Sky {                                 // the sky at scene+0x6ac
    void Update(SkyDevice* device, Camera* camera, DrawContext* world, float dt); // 0x475eb0
    void Render(SkyDevice* device, Camera* camera);                         // 0x475c00
};
#endif
#if 0 // 2026-12-15 (iteration 234): U40A850Prop::Fn 0x40a850 (include/unk_40a850.h; Stage::StepElements)
struct S6Elem { void Fn(int a); };            // original: FUN_0040a850
#endif

#if 0 // 2026-12-15 (iteration 234): RaceScene member views, retired (see above)
// Device with a vtable; only the used slots are real (0x80, 0x84, 0xa8, 0xcc).
class S6Device {
public:
    virtual void s0() {} virtual void s1() {} virtual void s2() {} virtual void s3() {}
    virtual void s4() {} virtual void s5() {} virtual void s6() {} virtual void s7() {}
    virtual void s8() {} virtual void s9() {} virtual void s10() {} virtual void s11() {}
    virtual void s12() {} virtual void s13() {} virtual void s14() {} virtual void s15() {}
    virtual void s16() {} virtual void s17() {} virtual void s18() {} virtual void s19() {}
    virtual void s20() {} virtual void s21() {} virtual void s22() {} virtual void s23() {}
    virtual void s24() {} virtual void s25() {} virtual void s26() {} virtual void s27() {}
    virtual void s28() {} virtual void s29() {} virtual void s30() {} virtual void s31() {}
    virtual void v80(int a);                  // 0x80
    virtual void v84(int a, int b);           // 0x84
    virtual void s34() {} virtual void s35() {} virtual void s36() {} virtual void s37() {}
    virtual void s38() {} virtual void s39() {} virtual void s40() {} virtual void s41() {}
    virtual void va8(int a);                  // 0xa8
    virtual void s43() {} virtual void s44() {} virtual void s45() {} virtual void s46() {}
    virtual void s47() {} virtual void s48() {} virtual void s49() {} virtual void s50() {}
    virtual void vcc(float a, float b, float c, float d, int e); // 0xcc
};

struct S6Int3 { int x, y, z; };

// Object with slots 1 and 5 used.
class S6Object {
public:
    virtual void s0() {}
    virtual void v4(int a);                   // slot 1
    virtual void s2() {} virtual void s3() {} virtual void s4() {}
    virtual void v14(S6Device* dev, struct S6View* view); // slot 5
    BYTE unk4[0x10];
    int x, y, z;                              // 0x14 (copy of the view position)
};

// Slot 1 of the object at scene+0x6b0.
class S6Hook {
public:
    virtual void s0() {}
    virtual void v4(int a, int b, int c, void* scene, int d);
};

struct S6View {                               // draw context / view
    BYTE unk0[0x14];
    int x, y, z;                              // 0x14
    BYTE unk20[0x124 - 0x20];
    float nearPlane;
    float farPlane;
    float fov;
    float Get124() { return nearPlane; }
    float Get128() { return farPlane; }
    float Get12c() { return fov; }
};

struct S6Handle { BYTE unk0[0xc]; int value; };   // object at scene+0x13a4

#endif
// 2026-12-15 (iteration 233): the first word is the item's collision mesh (passed to TriCollector::Gather 0x418a70). Old line:
#if 0
struct S6Item { int id; int pad[6]; float x; float y; float z; float r; };   // x at 0x1c, r at 0x28
#endif
struct S6Item { TriMesh* mesh; int pad[6]; float x; float y; float z; float r; }; // x at 0x1c, r at 0x28
struct S6Inner {
    BYTE unk0[0x24];
    S6Item** first;                           // cell+0x30
    S6Item** last;                            // cell+0x34
    int Size() { return first == 0 ? 0 : (last - first); }
    // fakematch: volatile re-read keeps the original's indexed reload instead of a strength-reduced pointer walk
    S6Item* Item(int i) { return (*(S6Item** volatile*)&first)[i]; }
};
#if 0 // 2026-12-15 (iteration 234): the cell is StageLoader (Stage::Cell 0x411080); S6Inner is the view of its TimedLists (lists.c at +0x20)
struct S6Cell {
    BYTE unk0[0xc];
    S6Inner in;
};
#endif
#if 0 // 2026-12-15 (iteration 234): S414Sphere (unk_414330.h), Contains 0x414370
struct S6Pos { float x, y, z, r; int Near(float* center, float radius); }; // original: FUN_00414370
typedef S6Pos S6Sphere;
#endif
// 2026-12-15 (iteration 233): S6Collector is TriCollector (include/unk_418570.h); its Add is TriCollector::Gather. Old line:
#if 0
struct S6Collector { void Add(int id); };     // original: FUN_00418a70
#endif

#if 0 // 2026-12-15 (iteration 234): RaceScene is the Stage (see above)
class RaceScene {
public:
    void CollectVisible(float* view, struct S6Ctx* ctx);
    void SyncElements();
    void SetRace(void* race);
    void StepElements(int a);
    void ReloadModels(int a);
    void RenderSky(S6Device* dev, S6View* view);
    void UpdateWeather(int a, int b, int c, int d);
    void UpdateSky(SkyDevice* dev, Camera* cam, DrawContext* world, float dt);
    void CollectNearPoint(TriCollector* out, S6Pos* pos);
    void CollectInSphere(TriCollector* out, S6Sphere* sph);
    S6Cell* Cell(float* pos);                 // original: FUN_00411080
    void Visit(S6Cell* cell, S6Ctx* ctx);     // original: FUN_00410f70
    void Refresh();                           // original: FUN_004149d0
    void Finish();                            // original: FUN_00417430
    BYTE unk0[0x18];
    S6Object* object;                         // 0x18
    BYTE unk1c[0x88 - 0x1c];
    std::vector<U40A7B0Owner*> elems;         // 0x88
    BYTE pad98[0xd4 - 0x98];
    ModelTextures modelTextures;              // 0xd4 (1-byte empty class)
    BYTE padd5[0xf4 - 0xd5];
    ModelRoot modelRoot;                      // 0xf4 (1-byte empty class)
    BYTE padf5[0x6ac - 0xf5];
    S6Sky* sky;                               // 0x6ac
    S6Hook* hook;                             // 0x6b0
    BYTE pad6b4[0x9e8 - 0x6b4];
    int needsRefresh;                         // 0x9e8: FUN_00411170 calls Refresh() when set
    BYTE pad9ec[0x1374 - 0x9ec];
    int hasHandle;                            // 0x1374: add the handle's value to the collector when set (guess)
    BYTE pad1378[0x13a4 - 0x1378];
    S6Handle* handle;                         // 0x13a4
};
struct S6Ctx : GrowArray {};              // draw context: growable array at +0x124
#endif
#endif
