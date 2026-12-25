/* CarObject (0x45e480-0x464aaf): the complete layout of the Car object (0x1f30c bytes) as the real
 * Car constructor 0x45e480 / destructor 0x461a40 see it. Map: analysis/range-45e480.md.
 *
 * Why a second class: `Car` in race.h only names the fields the earlier modules read and is
 * viewed through file-local structs everywhere else. CarObject declares EVERY member that the
 * constructor's EH unwind table (handler 0x4db2a0, 78 member states 0..0x4d) lists, as its real
 * type, in construction order at its exact offset, so that
 *   - the member construction sequence and the unwind state numbers of the constructor, and
 *   - the member destruction sequence and the unwind table of the destructor (handler 0x4db7c1)
 * come out of the compiler as in the original. CarObject::CarObject / CarObject::~CarObject ARE the
 * original Car::Car / Car::~Car; the class name is free (match.py compares by address).
 *
 * Rules for writers of other functions of this TU (the constructor, the three loaders):
 *   - Include order: "race.h" "net_session.h" "rallytrophy.h" "car.h" (this header includes
 *     them itself, and the headers of every member type, so it is self-contained).
 *   - Do not add data members with destructors: every embedded object below is one EH state, and
 *     the state numbers are checked against the original table (see the list in the .cpp).
 *   - Plain data between the EH members is `unkXXXX` BYTE padding or a named scalar; rename/split
 *     padding freely (keep the offsets: the typedef checks at the end of this file enforce them).
 *   - Types whose constructor/destructor is "empty" in the original (all of them fold to the shared
 *     0x490ad0 / 0x402c90 in the exe) are declared with empty user ctor/dtor (EmptyBlock<N>,
 *     RawMatrix, Vec3): this produces the EH vector constructor iterator calls the original has.
 *   - Classes whose ctor/dtor are out of line in the original (cache objects, recorder, mesh list,
 *     the emitters, Wheel, SkidMarks, Drivetrain...) are only declared here, never defined inline.
 * Verified against the original: construction order = member order, 78 states (0x4e members
 * 0..0x4d), see the table above CarObject::~CarObject in src/car.cpp.
 * 2026-12-15 (iteration 210, Car plan step 5): there is no second class any more. CarObject is renamed Car and is THE
 * Car: this layout plus every Car method (the old partial view of unk_481390.h is disabled there, that header keeps
 * `class Car;`). The text above describes the two-class state; read CarObject as Car. */
// Formerly include/unk_45e480.h.
#ifndef CAR_H
#define CAR_H

#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "drivetrain.h"
#include "spring_follower.h"
#include "wheel_spray.h"
#include "exhaust_smoke.h"
#include "car_tyre_smoke.h"
#include "car_debris.h"
#include "skid_marks.h"
#include "car_light.h"
#include "car_snapshot.h"
#include "rec_pool.h"
#include "car_body.h"
#include "model_triangle_cache.h"
// wheel.h (Wheel) and car_sounds.h (SoundLayer) both define a NameString helper; rename the
// one of the Wheel header so that the two can be included into one TU.
// 2026-12-15 (iteration 207): the Wheel header's types are now WheelNameString / WheelTyreSurface themselves; the
// `#define NameString NameString_46c2c0` / `#define TyreSurface TyreSurface_46c2c0` pair and its #undefs are gone.
#include "wheel.h"
#include "car_sounds.h"
#include "light.h"
#include "texture_cache.h"           // 2026-12-15 (iteration 239): TextureCacheState (the car's texture cache, CarTextureCache)
#include "mesh_set.h"                // 2026-12-15 (iteration 239): MeshSet (the OwnedSet members)
#include <stddef.h>

// ---------------------------------------------------------------------------------------------
// Helper types (everything here is only a layout/ctor/dtor shape)
// ---------------------------------------------------------------------------------------------

// A block with an empty constructor and destructor (the original's ctor folds to 0x490ad0, the
// dtor to 0x402c90). Used for the members of unknown content.
template <int N>
struct EmptyBlock {
    EmptyBlock() {}
    ~EmptyBlock() {}
    BYTE data[N];
};

// A member of unknown content made of two ints (empty ctor/dtor like EmptyBlock).
struct EmptyInts8 {
    EmptyInts8() {}
    ~EmptyInts8() {}
    int first;
    int second;
};

// The 0x18-byte member at Car+0x14e8 (empty ctor/dtor like EmptyBlock<0x18>); its last word is the stage.
struct CarStageRef {
    CarStageRef() {}
    ~CarStageRef() {}
    float savedPos[3];                 // 0x00: copy of the body position (PhysicsStep restores it after a collision)
#if 0 // 2026-12-19 (iteration 274): named (Car::CollideWithCar 0x458590 counts a body contact on both cars, StageSign::Step 0x40a850 a sign
      // hit on the car, Car::ApplyCarCollisions 0x458690 resolves the contacts while it is > 0 and clears it; PhysicsStep / the reset clear it). Old line:
    int unk14f4;                       // 0x0c: Car+0x14f4
#endif
    int hits;                          // 0x0c: Car+0x14f4: body contacts (other cars, stage signs) since the last ApplyCarCollisions
    int applied;                       // 0x10: Car+0x14f8, contacts already applied to the body
    Stage* stage;                      // 0x14: Car+0x14fc
};

// A 12-byte record of the car (Car+0x1f24c, eight of them); Reset clears its first int.
struct QueuedSpeech {
#if 0 // 2026-12-15 (iteration 210): superseded by the three fields of CarSoundView's CrashSlot (include/unk_4666a0.h)
    int flag;                          // 0x00
    BYTE unk4[8];
#endif
    int id;                            // 0x00: queued speech id (0 = free)
    int aux;                           // 0x04: second QueueSpeech argument
    int timeout;                       // 0x08: race time until which it may still be spoken
};
// 2026-12-15 (iteration 211): tried CrashSlot (include/unk_4666a0.h, the same three ints) in its place: same layout, but -4 symbols flip FUN_004a2440
// (winmain.cpp) and SaveGame::LoadSlot (unk_44d260.cpp); unused typedefs needed >= 16 (winmain) / 8 (LoadSlot) on top, no real set of that size
// found; CarSlot12 stays until the residue is planned (analysis/NOTES.md iteration 211).

// Anything the car owns through a pointer and deletes virtually (`push 1; call [vtable+0]`): the
// car body (0x24, 0x284 bytes, ctor 0x41bab0), the shadow caster (0x1f18, 0x178 bytes, ctor
// 0x4ba5a0), the shadow renderer (0x20ec, ParallelShadow, 0x330 bytes, ctor 0x4703c0) and 0x1bce4.
// 2026-12-24 (iteration 341): PolyObject retired (no user left). Previous lines: commit 14e29c31.

// A model-part object (0x12c bytes, ctor 0x4a6910(partName), vtable 0x4e2930): wipers, interior,
// steering wheel, indicators, tyre shadows, crash parts, window/glow sprites. Virtual destructor.
// 2026-12-15 (iteration 208): this is the same class as ModelObject in include/model_triangle_cache.h (ctor 0x4a6910, vtable 0x4e2930,
// 0x12c bytes, mesh list at +0x124, triangle cache at +0x128, virtual destructor); that header is the one declaration now. The old
// EffectBase-based stand-in is kept below, disabled (its FUN_004a6d30 is RebuildTriangleCache 0x4a6d30; SetParent 0x4b2b30 is a SceneNode member):
#if 0
class ModelObject : public EffectBase {
public:
    // Builds from a model part; helper 0x4a7560 copies base state and mesh refs,
    // then 0x4a6d30 refreshes the derived triangle cache when the source has one.
    ModelObject(class ModelFilePart* part); // 0x4a6910
    void SetParent(void* parent);      // 0x4b2b30
    // Rebuilds the derived triangle cache at +0x128 from mesh zero at +0x124
    // (observation: REA evidence ev_d69f45e2e135b4a78e1d9995998d6f288e76143b87ad21962eb819f860567ec3).
    void FUN_004a6d30();               // 0x4a6d30
    BYTE unk4[8];
    BYTE flags;                        // 0x0c
    BYTE unkd[0x12c - 0xd];
};
#endif

// 2026-12-16 (iteration 246): CarList (and its comment) moved to include/car_list.h (the model loader's material list is the same template).
#include "list.h"
// fakematch: 2026-12-16 (iteration 246): the material node typedef of src/unk_45e480.cpp (its out-of-line Next 0x464990 / Data 0x4649a0 are defined through it;
// named CarMaterialNode because src/car_render.cpp has its own MaterialNode view of the same node)
// lives here, next to the Car's material lists: the lists' element type change (CarList<Sprite*>, std::vector<Sprite*>) flipped winmain's
// FUN_004a2440 (1973 bytes, the declaration-count reactor); typedef k-probes at this point: exact at +1, +2, +3.
// 2026-12-25 (iteration 350): the typedef CarMaterialNode, which nothing used, is gone.

// A 0xd4-byte sprite/material held by the three model lists. It is destroyed through the
// compiler-style scalar deleting destructor 0x462330 (a direct call, `push 1`), see the .cpp.
class MaterialSprite : public Sprite {
public:
    MaterialSprite() {}
    void* ScalarDelete(unsigned int flags); // 0x462330
#if 0 // 2026-12-15 (iteration 239): Sprite::Assign 0x4a87f0 (include/sprite.h); the copy loop passes the MaterialSprite as its Sprite base
    void Assign(const MaterialSprite* other); // 0x4a87f0
#endif
};

// 2026-12-15 (iteration 245): ModelFilePart is ModelObject (include/model_object.h): bits is SceneNode::id (0x08), pivot position (0x14), matrix
// local (0x20), name the SceneNode::name pointer (0x118 in the string at 0x114), meshes ModelObject::meshes (0x124); FirstMesh 0x4649b0 is a
// ModelObject member. ModelFile::parts are ModelObject*. Old text:
#if 0
// A model-file part (the objects of the .bmf, 0x12c+ bytes): the mesh container lives at +0x124.
class ModelFilePart {
public:
#if 0 // 2026-12-15 (iteration 237): the mesh is MeshList::At's MeshNode (SnapMesh view retired)
    SnapMesh* FirstMesh();             // 0x4649b0: meshes.At(0), out of line
#endif
    MeshNode* FirstMesh();             // 0x4649b0: meshes.At(0), out of line
    BYTE unk0[8];
    int bits;                          // 0x08: 1 << car counter (which cars use the part)
    BYTE unkc[0x14 - 0xc];
    float pivot[3];                    // 0x14: part origin
    RawMatrix matrix;                  // 0x20 (the row at 0x40 is the part's z axis)
    BYTE unk60[0x118 - 0x60];
    char* name;                        // 0x118: std::string pointer of the part name at 0x114
    BYTE unk11c[0x124 - 0x11c];
#if 0 // 2026-12-15 (iteration 237): MeshList (SnapMeshList view retired)
    SnapMeshList meshes;               // 0x124
#endif
    MeshList meshes;                   // 0x124
};
#endif

// The loaded .bmf model of a car part (stack object of the constructor, 0x80 bytes, ctor 0x4af950, dtor
// 0x4afe20): the parts list at +0x28 and the owned objects at +0x48.
// 2026-12-15 (iteration 244): the one definition is include/unk_4af950.h (parts are ModelFilePart*, objects SceneNode*: deleted
// through the virtual destructor as PolyObject was); this copy made unk_4af950.h after this header a C2011. Old text:
#if 0
class ModelFile {
public:
#if 0 // 2026-12-15 (iteration 239): the cache is TextureCacheState
    ModelFile(const char* path, const char* dir, class CarTextureCache* cache, void* materials, int flag); // 0x4af950
#endif
    ModelFile(const char* path, const char* dir, TextureCacheState* cache, void* materials, int flag); // 0x4af950
    ~ModelFile();                      // 0x4afe20
    BYTE unk0[0x28];
    std::vector<ModelFilePart*> parts; // 0x28
    BYTE unk38[0x48 - 0x38];
    std::vector<PolyObject*> objects;  // 0x48
    BYTE unk58[0x80 - 0x58];
};
#endif
class ModelFile;                       // include/model_file.h

// One row of the car class table at 0x4fb0f8 (12 bytes).
// 2026-12-24 (iteration 342): the row is a detail level of a car (Car::detailLevel), no class of cars.
struct CarDetailLevel {
    int textureDetail;                 // 0x00
    BYTE useBodyLod;                   // 0x04
    BYTE useTyreLod;                   // 0x05
    BYTE hasInterior;                  // 0x06
    BYTE shadowBodyLod;                // 0x07
    int shadowSize;                    // 0x08
};

// The object behind Car+0xfa0 (0x3c bytes) and Car+0xfa4 (0x20 bytes): shared model/texture
// caches, either borrowed from the game object (arg a) or owned by the car (Car+0xfa8 != 0).
// 2026-12-15 (iteration 239): CarModelCache is ModelCacheState (include/model_cache.h: ctor 0x4ade40, dtor 0x4ade80, Release 0x4ae0e0 takes the
// ModelObject; flag0 is `grouped`). Old text:
#if 0
class CarModelCache {
public:
    CarModelCache();                   // 0x4ade40
    ~CarModelCache();                  // 0x4ade80
    void Release(void* object);        // 0x4ae0e0: give a model object back to the cache
    int flag0;                         // 0x00: set to 1 by the car constructor that creates the cache
    BYTE data[0x38];
};
#endif
#include "model_cache.h"             // 2026-12-15 (iteration 239): ModelCacheState (CarModelCache)
typedef ModelCacheState CarModelCache;
// 2026-12-15 (iteration 239): CarTextureCache is TextureCacheState (include/texture_cache.h: ctor 0x4aee00, dtor 0x4aee20, SetDetail 0x4aeec0,
// Load 0x4aef30, 0x20 bytes); the Stage's StTexCache is the same class. Old text:
#if 0
class CarTextureCache {
public:
    CarTextureCache();                 // 0x4aee00
    ~CarTextureCache();                // 0x4aee20
    void SetDetail(int level);         // 0x4aeec0
    Texture* Load(const char* name, int flags); // 0x4aef30: loads a file, or finds it again
    BYTE data[0x20];
};
#endif
typedef TextureCacheState CarTextureCache;

// 2026-12-15 (iteration 239): OwnedSet is MeshSet (include/mesh_set.h: dtor 0x401c30; LoadWipers / LoadDriver create them with ctor 0x401c10 and
// fill them with Load 0x401cf0); the Car members below are MeshSet*. Old text:
#if 0
// Owned helper objects with a non-virtual out-of-line destructor 0x401c30 (deleted as `~T(); delete`).
class OwnedSet {
public:
    ~OwnedSet();                       // 0x401c30
    BYTE data[0x14];
};
#endif

// 2026-12-15 (iteration 239): MeshHandleList is ChunkList (include/unk_4b8b10.h: dtor 0x4b9b20, AddFlagged 0x4b9b50; its constructor is the
// shared 22-byte vector constructor 0x405580, declared there); Car::meshes is a ChunkList. Old text:
#if 0
// The list of mesh handles at Car+0x20f0: ctor 0x405580 (shared tiny ctor), dtor 0x4b9b20.
class MeshHandleList {
public:
    MeshHandleList();                  // 0x405580 (folded with Config::Config)
    ~MeshHandleList();                 // 0x4b9b20
#if 0 // 2026-12-15 (iteration 237): the parameter is a MeshModel (ChunkList::AddFlagged 0x4b9b50, include/unk_4b8b10.h)
    void Add(SnapMesh* mesh);          // 0x4b9b50
#endif
    void Add(MeshModel* mesh);         // 0x4b9b50
    BYTE data[0x10];
};
#endif

// 2026-12-15 (iteration 208): the recorder at Car+0x1bed0 is RecPool (unk_401000.h, same ctor 0x401270 / dtor 0x4012d0, 0x2c bytes);
// its old stand-in class is withdrawn; the comment lines stay:
// The replay/ghost recorder at Car+0x1bed0 (0x2c bytes): ctor 0x401270, dtor 0x4012d0.
#if 0
class CarRecorder {
public:
    CarRecorder();                     // 0x401270
    ~CarRecorder();                    // 0x4012d0
    BYTE data[0x2c];
};
#endif

// One of the four window records at Car+0x1bcf0 (0x10 bytes, inline zeroing ctor, no dtor).
// 2026-12-24 (iteration 348): was CarLamp; the records belong to the four windows, not to lamps.
struct CarWindow {
    CarWindow()
    {
        target = 0;
        intact = 0;
        damaged = 0;
        broken = 0;
    }
    // 2026-12-15 (iteration 214): was `int* target; int off; int on;` (the constructor writes the material's texture slot, as LightRec::target).
    Texture** target;                  // 0x00: the material's texture slot
    Texture* intact;                   // 0x04
    Texture* damaged;                  // 0x08
    BYTE broken;                       // 0x0c
    BYTE unkd[3];
};

// One light record (0x1c bytes; 12 per car in five arrays at Car+0x1bd40...): ctor 0x464a70 (the
// vector constructor iterator calls it), empty destructor (0x402c90).
#if 0 // 2026-12-15 (iteration 213): superseded by the typed LightRec below
struct LightRec {
    LightRec();                        // 0x464a70
    ~LightRec() {}
    CarLight* light;                   // 0x00: the glow sprite (deleted by ~CarObject)
    BYTE flag;                         // 0x04
    int mesh;                          // 0x08
    int unkc;                          // 0x0c
    int unk10;                         // 0x10
    int unk14;                         // 0x14
    int unk18;                         // 0x18
};
#endif
// 2026-12-15 (iteration 213): the field roles, from the readers (UpdateLights 0x45de90, RebuildLights 0x45a980, AttachLights 0x4646c0,
// the snapshot restore 0x46bb90) and the writer (the constructor's glow-material branches): `mesh` is MeshModel::Find(light position)
// (0x4b9790, float* in include/unk_4b8b10.h; UpdateLights breaks the light when *mesh > 0.3), `target` is the glow material's texture slot
// (the constructor stores the material and its first dword, `off`), `on` the value the broken light writes (never set: 0).
struct LightRec {
    LightRec();                        // 0x464a70
    ~LightRec() {}
    CarLight* light;                   // 0x00: the glow sprite (deleted by ~CarObject)
    BYTE broken;                       // 0x04: set when the light is broken (was `flag`)
    float* damage;                     // 0x08: the damage value of the body mesh nearest the light
    Texture** target;                  // 0x0c: the glow material's texture slot (the light is on while it holds `off`)
    Texture* intact;                   // 0x10: the texture while intact
    int unk14;                         // 0x14
    Texture* damaged;                  // 0x18: the texture when broken
};

// The queue at Car+0x1f160 (0xa8 bytes; ctor 0x40b4e0, push 0x40b580, flush 0x40b600): two arrays
// with empty element ctor/dtor; the destructor is compiler-generated (0x4649f0).
// 2026-12-24 (iteration 336): CarEventQueue was the TrailQueue. Previous lines: commit f36ec135.
#include "trail_queue.h"

// The glow parameters of one kind of light (car.ini: {Front,Rear,Brake,Reverse}Flare{Radius,Sharpness,AlphaMin}).
struct FlareParams {
    float radius;                      // 0x00
    float exponent;                    // 0x04
    float bias;                        // 0x08
};

// 2026-12-15 (iteration 233): CarTrace is TriCollector (include/unk_418570.h, via unk_481390.h): Car::vec1430 / vec1464 are the sweep
// query class (Cast 0x418b90, ContactList 0x419be0; its vector reserve 0x4bcf30 / erase 0x484380 out of line). Old text:
#if 0
// A 0x34-byte recording buffer (Car+0x1430 and Car+0x1464): a vector with the capacity limit 0x11 stored at +0x30.
struct CarTrace {
    CarTrace() { limit = 0x11; }
    void Reserve(unsigned int n);      // 0x4bcf30 (vector::reserve, out of line)
#if 0 // 2026-12-15 (iteration 216): IntVector (include/unk_481390.h) is the same vector with the out-of-line Erase 0x484380
    std::vector<int> v;                // 0x00 (reserve(0x400) by the car constructor)
#endif
    IntVector v;                       // 0x00 (reserve(0x400) by the car constructor)
#if 0 // 2026-12-15 (iteration 216): the query box and sphere pointer are members (Car::PlaceAt's sweep query, the file-local W7_Query before)
    BYTE unk10[0x30 - 0x10];
#endif
    BYTE unk10[0x14 - 0x10];
    float minX, minY, minZ;            // 0x14: box of the sphere sweep
    float maxX, maxY, maxZ;            // 0x20
    SceneSphere* sphere;               // 0x2c: the swept sphere (Stage::Collect fills the triangle list)
    int limit;                         // 0x30
};
#endif

// ---------------------------------------------------------------------------------------------
// CarObject
// 2026-12-15 (iteration 210): the class below is Car (was CarObject).
// ---------------------------------------------------------------------------------------------
// One suspension record of the car (Car+0xce8 + n*0x34, one per wheel): an EmptyBlock<0x34> with named fields. It stays
// the EmptyBlock<0x34> instantiation (a separate struct type would give the constructor/destructor other symbols).
template <>
struct EmptyBlock<0x34> {
    EmptyBlock() {}
    ~EmptyBlock() {}
    // 2026-12-17 (iteration 260): the minimum length as an inline accessor: Car::PlaceAt's spring clamp reads it twice
    // (the original reloads suspMin for the clamped value: `fld top; fld ly; fsub st,st(1)` twice, which a plain re-read CSEs).
    float MinLength() const { return suspMin; }
    Vec3 anchor;                       // 0x00: attachment point of the spring on the body (2026-12-25, iteration 350: was float[3])
    float springConst;                 // 0x0c: frontConst/rearConst[setup[2]]
    float bump;                        // 0x10: frontBump/rearBump[setup[2]]
    float rebound;                     // 0x14: frontRebound/rearRebound[setup[2]]
    float rest;                        // 0x18: frontRest/rearRest[setup[2]]
    float suspMin;                     // 0x1c
    float suspMax;                     // 0x20
    // 2026-12-24 (iteration 348): was compress, which said the opposite.
    float length;                      // 0x24: distance from the top of the travel (large = extended)
    float vel;                         // 0x28: its rate of change
    // 0x2c: the bump-stop length frontBumperLength/rearBumperLength. The constructor copies it as the int
    // register bits (limitBits); the suspension code reads it as a float and compares the bits.
    union {
        float limit;
        int limitBits;
    };
    float bumperConst;                 // 0x30: stiffness of the bump stop (frontBumperConst/rearBumperConst)
};
typedef EmptyBlock<0x34> CarSpring;

// One contact of the car in this step (Car::AddContact 0x459890 adds it, Car::ProcessContacts 0x459910 fills in the factors and turns it into dents and damage).
// 2026-12-25 (iteration 350): was EmptyBlock<0x28> here, DmgContact with DmgVec3 in include/car_damage.h and HitRec with HitVec in src/car_damage.cpp. Previous lines: commit 136fa465.
struct DamageContact {
    float strength;                    // 0x00
    Vec3 pos;                          // 0x04: local point
    Vec3 dir;                          // 0x10
    float amount;                      // 0x1c: factor 0..1
    float innerRadius;                 // 0x20: factor * 0.2
    float outerRadius;                 // 0x24: factor * 0.7 + 0.1
};

// The 8-byte dashboard origin at Car+0x1ed0 (the EmptyBlock<8> instantiation, as for CarSpring: a separate struct would
// give the constructor/destructor other symbols). Every gauge quad is scaled from it.
// 2026-12-15 (iteration 212 merge): fakematch: the x/y + xy[2] union is the declaration shape, not evidence: plain `float x, y;` flips FUN_004a2440
// (winmain.cpp, the declaration-count reactor); `float xy[2]` alone and this union are exact. The gauges read x and y.
// 2026-12-24 (iteration 341): that fakematch is gone: dashPos is a Vec2, the EmptyBlock<8> specialization is retired. driverType is an int
// (LoadCarIni stores all four bytes). Previous lines: commit a8c87605.

// The 0x10-byte member at Car+0x1498 (the EmptyBlock<0x10> instantiation, as for CarSpring): the copy of the body's four
// state ints (body+0x14c) that PhysicsStep restores after a collision.
template <>
struct EmptyBlock<0x10> {
    EmptyBlock() {}
    ~EmptyBlock() {}
    int saved[4];                      // 0x00
};

// 2026-12-24 (iteration 348): many members have new names (analysis/fields.csv lists them). Previous lines: commit 136fa465.
class Car {
public:
    // Arguments (all but a are stored): a = shared cache block (Game+0x139404) or 0 = own caches,
    // b = car model number (data/cars/car_<b>/), c = car class row, d = kind (0 local, 1 remote,
    // 2 replay; guess), e, f = player slot / detail (+0x1ec0), g = flags (bit0 spectator view,
    // bit1 no reflection object, bit2 no sounds).
    // 2026-12-24 (iteration 342): corrected by Player::CreateCar: c = detail level (row of g_carDetailLevels, 4 = ghost car), d = reflection detail, e = 0 for the ghost car (never read), f = effect detail.
    Car(CarTextureCache* a, int b, int c, int d, int e, int f, unsigned int g); // 0x45e480
    ~Car();                            // 0x461a40
    void ResetMessage()                // 0x464a50
    {
        messageId = 0;
        messageTime = -60000;
    }

    // Methods that live in this module (implemented by other work groups).
    void LoadCarIni(const char* path, unsigned int checksum);    // 0x462350
    void LoadTiresIni(const char* path, unsigned int checksum);  // 0x4634e0
    void LoadTextures(const std::string& dir);                   // 0x463940
    void SetLightIntensity(float level);                         // 0x4644b0
    void AttachStage(Stage* stage, int b);                       // 0x464530
    void ResetControls();                                        // 0x464680
    void AttachLights();                                         // 0x4646c0
    // 2026-12-15 (iteration 208): the declarations below are phantoms (CarObject has no such methods; the functions are Car::ResetState
    // 0x464800 and Car::SetObjectField 0x464940 in unk_481390.h), so they are withdrawn; the constructor calls the Car methods through `this`.
#if 0
    void Reset();                                                // 0x464800
    void SetVectorValue(int v);                                  // 0x464940
#endif
    // Methods implemented elsewhere that the destructor and the constructor call.
    void ReleaseSounds();                                        // 0x466fe0
    void InitSounds(const std::string& dir);                     // 0x4666a0
#if 0 // 2026-12-15 (iteration 208): phantom, the function is Car::LoadDriver 0x455070 (unk_452b20.cpp)
    void FUN_00455070(const char* driverDir);                    // 0x455070
#endif
    void LoadWipers(const std::string& dir);                   // 0x455ec0
    void LoadRainDrops(const std::string& dir);                   // 0x4560a0
#if 0 // 2026-12-15 (iteration 208): phantom, the function is Car::SetCockpitView 0x4691e0 (unk_468c40.cpp)
    void SetCockpit(int cockpit);                                // 0x4691e0
#endif
    void LoadTyreDynamics(int value);                                // 0x465e90
    void SetGearingPreset(int value);                                // 0x466500
    void SetSuspensionPreset(int value);                                // 0x466520
    void SetBalancePreset(int value);                                // 0x466590
    void SetSteeringPreset(int value);                                // 0x466610
    void EmptyStub();                                         // 0x48e660 (empty, folded)
    void RepairAll();                                         // 0x45a850
    // Methods of the update/physics module (src/car_physics.cpp, defined there as the Car methods of race.h).
    // fakematch: 2026-12-15 (iteration 205): these four real declarations are the residue that keeps FUN_004a2440 0x4a2440 (winmain.cpp)
    // exact after the iteration-205 members above (it needs +6..+12 symbols after them, see analysis/NOTES.md); a probe of unused typedefs found the residue.
    // 2026-12-15 (iteration 205 residue fix): the four car-method declarations that stood here (UpdateSteering 0x45ad40,
    // ApplySuspensionForces 0x45c400, SetupBrakes 0x45cb80, SetBrake 0x45da60) are withdrawn: they are defined as Car:: methods
    // (src/unk_45ad10.cpp), not CarObject methods, so the declarations were phantoms.
    // fakematch: 2026-12-15 (iteration 205 residue fix): FUN_004a2440 0x4a2440 (winmain.cpp, a declaration-count reactor) is exact only with +6..+12
    // symbols after the iteration-205 members; the residue is +10 real members: car.ini locations (interiorLoc..coDriverLoc 0xff4..0x1030,
    // damageSpeedMin/Max 0x1080) and dashboard overlay values (0x1ed8..0x1f08), named from the CarIniView of src/unk_45e480.cpp.
    // 2026-12-15 (iteration 210, Car plan step 5): the methods of the former partial Car view (include/unk_481390.h) that the
    // declarations above lack, each defined as Car:: (the PlaceAt overload taking a Vec3 is a call-site spelling of 0x45cc30,
    // used by src/unk_491fb0.cpp). Declaration lines as they stood there:
    void ResetState();
    void SetBrake(float a);
    void SetReplayMode(int mode);
    void ClearDirt();
    void RespawnAtIndex(int index);
    void GetState(struct CarState* state);    // 0x465570
    void GetState2(struct CarState2* state);  // 0x465c40
    void BeginFrame(void* camera, int time, int dt);
    void Update(int dt);
    int CollideWithCar(Car* other);     // collide with another car
    void ApplyCarCollisions();
    void EndFrame();
    void RespawnAtResetPoint(int mode);
    void SetTransparent(int mode);        // car setup passes (slots 18/22)
    void SetBodyAlpha(float fade);
#if 0 // 2026-12-18 (iteration 267): the list is the DrawContext's roots (the body is added to them); the view is the Camera and the
      // context the DrawContext (RaceMode::DrawCars / DrawLights pass them as (view, context)). Old lines:
    void BuildVisibleParts(int a);
    void DrawCar(int a, int b, int c, Car* viewer); // slot 19
#endif
    void BuildVisibleParts(class DrawContext* context);
    void DrawCar(class Camera* view, class DrawContext* context, int dt, Car* viewer); // slot 19
#if 0 // 2026-12-18 (iteration 265): the camera is the view (RaceMode::DrawShadows' Camera, ShadowUpdater::Update's cam). Old line:
    void UpdateLighting(int a, int b);   // slots 20/23
#endif
#if 0 // 2026-12-18 (iteration 266): the context is the DrawContext (Car::SunFactor reads its roots at +0x124). Old line:
    void UpdateLighting(class Camera* view, int b); // slots 20/23
#endif
    void UpdateLighting(class Camera* view, class DrawContext* context); // slots 20/23
#if 0 // 2026-12-18 (iteration 267): (view, context) as DrawCar. Old line:
    void RenderShadow(int a, int b);   // slots 21/24
#endif
    void RenderShadow(class Camera* view, class DrawContext* context);   // slots 21/24
    struct CarSnapshot* SaveSnapshot(int a);
    void RestoreSnapshot(int a);
    CarSnapshot* GetSnapshot(int i) { return &snapshot[i]; }
    void ReloadTextures(int a);
    void StartSounds();
    void StopSounds();
    void UpdateSounds(int a);
    // 2026-12-24 (iteration 341): one declaration: the position is a Vec3 (StartPosition was a view), the matrix a SceneTransform. Previous lines: commit 14e29c31.
    void PlaceAt(const class Vec3& start, const struct SceneTransform& world); // 0x45cc30
    void SetupMirrorCamera(class ViewManager* view);
    void DrawMirror(float dt);
    // 2026-12-20 (iteration 282): the mirror's visibility test of another car's body (Car::DrawCar calls it on the viewer car; was
    // declared on the MirrorCar / CarRenderView views):
    int CanSee(class CarBody* body);     // 0x464ea0
    void DrawGauges();
    void FlushMessageQueue();
    void LoadReplay(const char* name);   // load the replay file
    void SaveReplay(const char* name);   // save the replay file
    void SuspendEffects();                 // 0x468bd0
    void SetState(PlayerSample* sample); // 0x4658a0: apply a network sample
    void ResumeEffects();                   // 0x468c00
    void SetState2(CarSetup* setup); // 0x465d80
    void RepairBody();               // 0x45a890
    // Work group W1 (F1 sounds, car_sounds.cpp); the fields are read through CarSoundView.
    void UpdateSurfaceSound();         // 0x468550
    // Work group S4 (src/car_checkpoints.cpp, include/car_checkpoints.h)
    void DetectStuck(float dt);       // 0x468720: stuck detection
    void UpdateSplits(int ms);              // 0x4689b0: split and lap times
    // work group S5 (car_model_parts.cpp, model parts)
    void SetCockpitView(int cockpit);    // 0x4691e0
    // Work group S6/S8 (0x469630-0x46a89f): render transforms, lighting, shadow, surface mix, gauges.
#if 0 // 2026-12-18 (iteration 265): the camera is the view. Old line:
    void UpdateShadowTarget(int a, int b);   // 0x4699d0
#endif
#if 0 // 2026-12-18 (iteration 266): the context is the DrawContext. Old line:
    void UpdateShadowTarget(class Camera* view, int b); // 0x4699d0
#endif
    void UpdateShadowTarget(class Camera* view, class DrawContext* context); // 0x4699d0
    void UpdateDirt(float k);              // 0x469ea0
    // Work group S7 (car_render.cpp): particle emission and tyre tracks.
    void EmitEffects(float a, float b, float c); // 0x469a20
    void UpdateTyreTracks();           // 0x46a000
    // Work group X2 (car_state.cpp, replay and network state glue)
    void CollectNearbyGeometry();               // 0x4581f0: called by SetState after the wheels are placed
    // Work group WG3 (car.cpp, tire.ini loader and wiring helpers)
    void SetEnvironmentMap(class Texture* texture); // 0x464940
    // Work group W1 (src/car_damage.cpp, damage helpers; FUN_0045a850 = RepairAll, FUN_0045a890 = RepairBody)
    void AddContact(class Vec3* a, class Vec3* b, float strength); // 0x459890
    void ApplyWheelDamage(int n);      // 0x45a7a0
    void RebuildLights();              // 0x45a980
    void RepairGearbox();              // 0x45ab30
    void RepairEngine();               // 0x45ab40
    void RepairDriveshaft();           // 0x45ab50
    void ResetBrakeDamage();           // 0x45ab60
    void ResetWheelDamage();           // 0x45ab90
    void ResetSteeringDamage();        // 0x45abc0
    float GetBrakeDamage();            // 0x45abf0
    float GetWheelDamage();            // 0x45ac40
    float GetSteeringDamage();         // 0x45ac90
    // Work group W2 (src/car_damage.cpp, car damage and contacts)
    void ProcessContacts();            // 0x459910: apply the buffered contact records to the damage state
    // Work group W8 (src/car_sun_factor.cpp, src/car_update_lights.cpp)
#if 0 // 2026-12-18 (iteration 266): the models are the DrawContext's roots (the SunModels view of include/unk_45dac0.h). Old line:
    float SunFactor(void* models);     // 0x45dac0: shade of the ground under the car
#endif
    float SunFactor(class DrawContext* context); // 0x45dac0: shade of the ground under the car (the context's ModelObject roots)
    void UpdateLights();               // 0x45de90
    // Work groups W3-W7 (src/car_physics.cpp, car update and physics step)
    void UpdateSteering(float dt);     // 0x45ad40: steering smoothing, wheel orientation matrices
    void PhysicsStep(float dt);        // 0x45bc20
    void ApplySuspensionForces();      // 0x45c400
    void UpdateWheelContact();         // 0x45c700
    void SetupBrakes();                // 0x45cb80
    void ShiftToSelectedGear();               // 0x4590b0: replay hook
    void UpdatePointVelocities();               // 0x452b20
    void UpdateSpringPoints(float dt);       // 0x452eb0
    void UpdateVisuals(float k);        // 0x453940
    // Work group F/H/I (src/car_animation.cpp, Car animation and driver models)
    void UpdateDriverTilt();               // 0x454d10: tilt of the driver and co-driver parts from the acceleration
    void LoadDriver(const char* dir);  // 0x455070
    // Work group G7 (src/car_environment_map.cpp, environment map)
#if 0 // 2026-12-18 (iteration 267): the view is the Camera DrawCar passes (Draw459270 reads its local / world). Old line:
    void Draw459270(class ViewManager* view, class DrawContext* context); // 0x459270
#endif
    void DrawEnvironmentMap(class Camera* view, class DrawContext* context); // 0x459270
    // fakematch: 2026-12-15 (iteration 210, Car plan step 5): the one-class switch moved two declaration-count reactors, FUN_004a2440 0x4a2440
    // (winmain.cpp) and SaveGame::LoadSlot 0x44d6a0 (unk_44d260.cpp); unused-typedef probes: exact again with +14..+16 symbols (LoadSlot
    // +6..+16). The residue is +14 real members named from the car views: contactTimer/effectsTimer/tracksTimer 0x1414 (Car::Update,
    // W4_CarView), the gauge maxima 0x1f08..0x1f14 (CarIniView), the nine event words 0x1f2b0..0x1f2d0 (CarSoundView, CarDamageView,
    // the respawn and light views) and CarSlot12's id/aux/timeout (CarSoundView's CrashSlot). Only the choice of this set is steered.

    int setup[5];                      // 0x00: CarSetup values (default 2; +0x8 = 2 set by the ctor)
    float brakeFrontShare;             // 0x14: share of the brake torque on the front axle (selected from brakeBalance)
    float lockIn;                      // 0x18: TireTurnAngleIn (scaled); steer < 0 gives it to the right wheel (UpdateSteering)
    float lockOut;                     // 0x1c: TireTurnAngleOut (scaled); steer < 0 gives it to the left wheel
    ViewManager* camera;               // 0x20: the car's camera
#if 0 // 2026-12-15 (iteration 208): superseded by the typed member below
    PolyObject* body;                  // 0x24: CarBody (new 0x284, ctor 0x41bab0)
#endif
    CarBody* body;                     // 0x24: CarBody (new 0x284, ctor 0x41bab0)
    Wheel wheel[4];                    // 0x28: state 0x00 (vector ctor 0x4c11f4, dtor callback 0x46c420), stride 0x330
    CarSpring spring[4];               // 0xce8: state 0x01, per-wheel geometry (Car+0xd00 + n*0x34)
    Drivetrain drivetrain;             // 0xdb8: state 0x02 (0x1e8 bytes)
    CarModelCache* modelCache;         // 0xfa0: borrowed (Game+0x139424) or new 0x3c
    CarTextureCache* textureCache;     // 0xfa4: borrowed (arg a) or new 0x20
    int ownsCaches;                    // 0xfa8
#if 0 // 2026-12-16 (iteration 246): the lists hold the loader's Sprites (ModelFile::ReadMaterial `new Sprite`; ModelFile takes CarList<Sprite*>*)
    CarList<MaterialSprite*> materials;   // 0xfac: state 0x03 (dtor 0x49ad30)
    CarList<MaterialSprite*> materials2;  // 0xfc0: state 0x04
    CarList<MaterialSprite*> materials3;  // 0xfd4: state 0x05 (copies made by the constructor's last loop)
#endif
    List<Sprite*> materials;           // 0xfac: state 0x03 (dtor 0x49ad30)
    List<Sprite*> materials2;          // 0xfc0: state 0x04
    List<Sprite*> savedMaterials;      // 0xfd4: state 0x05 (copies made by the constructor's last loop)
    // 2026-12-24 (iteration 342): was unkfe8: car.ini WheelDisplacement (x) and WheelAligningTorqueLimits (y, z).
    Vec3 steeringShake;                // 0xfe8: state 0x06 (first car.ini field, LoadCarIni writes 0xfe8..0x1430)
    RawVec3 interiorLoc;               // 0xff4: car.ini interior camera location (CarIniView, car.cpp)
    RawVec3 bumperLoc;                 // 0x1000
    RawVec3 hoodLoc;                   // 0x100c
    RawVec3 driverLoc;                 // 0x1018
    RawVec3 coDriverLoc;               // 0x1024
    int driverType;                    // 0x1030: digit of the driver model data/drivers/driver<N>/
    float bodyMass;                    // 0x1034: second argument of the CarBody constructor
    RawVec3 momentOfInertia;           // 0x1038
    RawVec3 centerOfMass;              // 0x1044
    RawVec3 aero;                      // 0x1050: per body axis drag coefficients
    // 2026-12-24 (iteration 342): the comments of the next points were swapped: 0x105c (AeroDragLoc) is where the drag acts, 0x1070 (CenterOfDownForce) the downforce.
    RawVec3 aeroDragLoc;               // 0x105c: application point of the downforce
    float linearDamping;               // 0x1068
    float angularDamping;              // 0x106c
    RawVec3 downForceCenter;           // 0x1070: application point of the drag
    float downForceConst;              // 0x107c
    float damageSpeedMin;              // 0x1080: car.ini damage speed range (CarIniView damageSpeedRange)
    float damageSpeedMax;              // 0x1084
    float reflectivity;                // 0x1088
    float opacityBias;                 // 0x108c
    RawVec3 driveLightPos;             // 0x1090
    RawVec3 driveLightColor;           // 0x109c
    float driveLightAngle;             // 0x10a8
    FlareParams flare[4];              // 0x10ac: front, rear, brake, reverse
    float steeringSpeeds[2];              // 0x10dc
    float steeringLimit;                  // 0x10e4: loaded, never read
    float steeringReduction;              // 0x10e8: loaded, never read
    float tireTurnAngleIn;                // 0x10ec
    float tireTurnAngleOut;               // 0x10f0
    float tireCenteringSpeed;             // 0x10f4
    float tireWidth;                      // 0x10f8
    float tireRadius;                     // 0x10fc
    float tireMass;                       // 0x1100
    float invTireMass;                    // 0x1104
    RawVec3 brakeBalance;                 // 0x1108
    float brakeTorque;                    // 0x1114
    float handBrakeTorque;                // 0x1118
    int unk111c;                          // 0x111c
    float frontCamberAngle;               // 0x1120
    float frontCamberTravelUp;            // 0x1124
    float frontCamberTravelDown;          // 0x1128
    float frontTireMomentOfInertia;       // 0x112c
    float frontSuspMin;                   // 0x1130
    float frontSuspMax;                   // 0x1134
    float frontRest[5];                   // 0x1138
    float frontConst[5];                  // 0x114c
    float frontStatic[5];                 // 0x1160
    float frontInvStatic[5];              // 0x1174
    float frontInvTravel[5];              // 0x1188
    float frontRollBar[5];                // 0x119c
    float frontBumperLength;              // 0x11b0
    float frontBumperConst;               // 0x11b4
    float frontBump[5];                   // 0x11b8
    float frontRebound[5];                // 0x11cc
    int solidRearAxle;                    // 0x11e0
    float rearCamberAngle;                // 0x11e4
    float rearCamberTravelUp;             // 0x11e8
    float rearCamberTravelDown;           // 0x11ec
    float rearTireMomentOfInertia;        // 0x11f0
    float rearSuspMin;                    // 0x11f4
    float rearSuspMax;                    // 0x11f8
    float rearRest[5];                    // 0x11fc
    float rearConst[5];                   // 0x1210
    float rearStatic[5];                  // 0x1224
    float rearInvStatic[5];               // 0x1238
    float rearInvTravel[5];               // 0x124c
    float rearRollBar[5];                 // 0x1260
    float rearBumperLength;               // 0x1274
    float rearBumperConst;                // 0x1278
    float rearBump[5];                    // 0x127c
    float rearRebound[5];                 // 0x1290
    int frontTraction;                    // 0x12a4
    int rearTraction;                     // 0x12a8
    float ffFrictionNominalLoad;          // 0x12ac
    float ffFrictionOffset;               // 0x12b0
    float ffCenteringNominalLoad;         // 0x12b4
    float ffCenteringOffset;              // 0x12b8
    RawVec3 hoodNormal;                   // 0x12bc
    RawVec3 hoodDirection;                // 0x12c8
    RawVec3 trunkNormal;                  // 0x12d4
    RawVec3 trunkDirection;               // 0x12e0
    BYTE unk12ec[0x12f4 - 0x12ec];
    float hoodMaxAngle;                   // 0x12f4
    float trunkMaxAngle;                  // 0x12f8
    int numWipers;                        // 0x12fc
    float wiperAnimSpeed;                 // 0x1300
    float wiperRadius[2];                 // 0x1304
    float wiper1Angle[2];                 // 0x130c
    float wiper2Angle[2];                 // 0x1314
    RawVec3 wiper1Pivot;                  // 0x131c
    RawVec3 wiper2Pivot;                  // 0x1328
    int skipInput;                        // 0x1334
    float throttle;                    // 0x1338: cleared by ResetControls
    float brake;                       // 0x133c: cleared by ResetControls
    float handbrake;                   // 0x1340: cleared by ResetControls
    float steerDigital;                // 0x1344: cleared by ResetControls
    float steerPeak;                   // 0x1348
    float steerAnalog;                   // 0x134c: cleared by ResetControls
    BYTE analog;                       // 0x1350: cleared by the constructor
    BYTE unk1351[0x1354 - 0x1351];
    float steerHist[8];                  // 0x1354: cleared by Reset
    int steerIndex;                    // 0x1374: cleared by Reset
    int steerCount;                    // 0x1378: cleared by Reset
    float dt;                          // 0x137c: step length (s)
    float invDt;                       // 0x1380: 1 / dt
    Vec3 frameAcceleration;            // 0x1384: states 0x07..0x12 (twelve separate Vec3 members)
    Vec3 frameStartVelocity;           // 0x1390
    Vec3 stepAcceleration;             // 0x139c
    Vec3 rearAcceleration;             // 0x13a8
    Vec3 frontAcceleration;            // 0x13b4
    Vec3 driverAcceleration;           // 0x13c0
    Vec3 coDriverAcceleration;         // 0x13cc
    Vec3 smoothAcceleration;           // 0x13d8
    Vec3 smoothRearAcceleration;       // 0x13e4
    Vec3 smoothFrontAcceleration;      // 0x13f0
    Vec3 smoothDriverAcceleration;     // 0x13fc
    Vec3 smoothCoDriverAcceleration;   // 0x1408
#if 0 // 2026-12-15 (iteration 210): superseded by the three named 50 Hz step timers below (Car::Update 0x45b900, W4_CarView timer1414..141c)
    float timer[3];                    // 0x1414
#endif
    float contactTimer;                // 0x1414: counts down 0.02 s steps of ProcessContacts (Car::Update)
    float effectsTimer;                // 0x1418: 0.02 s steps of EmitEffects
    float tracksTimer;                 // 0x141c: 0.02 s steps of UpdateTyreTracks
    int unk1420;                       // 0x1420: cleared by PlaceAt
    int unk1424;                       // 0x1424
    int cubeMapDraws;                  // 0x1428: draw counter of the environment map (Draw459270: even draws render two faces)
    // 2026-12-24 (iteration 348): was airborne, which said the opposite: it is not 0 when the last CarBody::Collide found a contact.
    int bodyContact;                   // 0x142c: nonzero = the body touches (CarBody::Collide); cleared by ResetControls
#if 0 // 2026-12-15 (iteration 233): TriCollector
    CarTrace vec1430;                  // 0x1430: state 0x13 (reserve(0x400) by the ctor); +0x1460 = 0x11
    CarTrace vec1464;                  // 0x1464: state 0x14 (reserve(0x400)); +0x1494 = 0x11
#endif
    TriCollector placementQuery;       // 0x1430: state 0x13 (reserve(0x400) by the ctor); +0x1460 = 0x11
    TriCollector nearbyQuery;          // 0x1464: state 0x14 (reserve(0x400)); +0x1494 = 0x11
    EmptyBlock<0x10> savedRotation;    // 0x1498: state 0x15
    RawMatrix savedMatrix;             // 0x14a8: state 0x16
    // 2026-12-15 (iteration 211): was blk14e8: the stage the car drives on (+0x14) with the contact bookkeeping around it (savedPos restored after
    // a collision, applied = contacts already applied to the body; src/unk_45ad10.cpp PhysicsStep, unk_481390.cpp/unk_48f130.cpp race loops).
    CarStageRef stageRef;               // 0x14e8: state 0x17 (Car+0x14fc, the stage, lies in 0x14f0..0x1500)
    RawMatrix tireSets[6];             // 0x1500: state 0x18
    RawMatrix tyreSurface[30];         // 0x1680: state 0x19 (30 surfaces)
    // 2026-12-24 (iteration 342): was unk1e00; nothing in the program writes it, so only the speed shakes the wheel.
    float aligningTorque;              // 0x1e00: its size sets how much the steering wheel shakes (UpdateVisuals, between unkfe8.y and .z)
    Vec3 hitNormal[4];                 // 0x1e04: state 0x1a
    float lastLoad[4];                 // 0x1e34: spring load of each wheel in the last step
    int wheelSurface[4];               // 0x1e44
    Vec3 hitPoint[4];                  // 0x1e54: state 0x1b
    Vec3 hitDepth[4];                  // 0x1e84: state 0x1c
    int cockpit;                       // 0x1eb4: set to 1 by the constructor
    int transparent;                   // 0x1eb8
    float DamageGearbox() const { return damageGearbox; }
    int detailLevel;                   // 0x1ebc: arg c
    int effectDetail;                  // 0x1ec0: arg f
    int tractionMask;                  // 0x1ec4: bit1 front traction wheels, bit0 rear
    // 2026-12-20 (iteration 278): the dashboard Sprites (LoadTextures `new Sprite` OverlayMetersKmh.tga / OverlayMetersMph.tga, DrawGauges
    // selects them with RenderDevice::vf35). Old lines:
#if 0
    int metersKmh;                     // 0x1ec8
    int metersMph;                     // 0x1ecc
#endif
    class Sprite* meters[2];           // 0x1ec8: km/h, mph (2026-12-24, iteration 343: was metersKmh, metersMph)
    Vec2 dashPos;                      // 0x1ed0: state 0x1d (dashboard position x, y)
    float overlayRpmLocation[2];       // 0x1ed8: car.ini dashboard overlay (CarIniView, car.cpp)
    float overlaySpeedLocation[2];     // 0x1ee0
    float overlayGearLocation[2];      // 0x1ee8
    RawVec3 overlayRpmSize;            // 0x1ef0
    RawVec3 overlaySpeedSize;          // 0x1efc
#if 0 // 2026-12-15 (iteration 210): superseded by the four car.ini gauge maxima below (CarIniView of src/unk_45e480.cpp names them)
    BYTE unk1f08[0x1f18 - 0x1f08];
#endif
    float overlayRpmMax;               // 0x1f08: car.ini dashboard overlay maxima (CarIniView)
    float overlaySpeedMax;             // 0x1f0c
    float interiorRpmMax;              // 0x1f10: interior gauge maxima (UpdateVisuals divides the rpm / speed by them)
    float interiorSpeedMax;            // 0x1f14
    // 2026-12-15 (iteration 226): typed as the ShadowCaster (include/unk_4ba440.h); old line:
#if 0
    PolyObject* shadow;                // 0x1f18: ShadowCaster (new 0x178, ctor 0x4ba5a0)
#endif
    // 2026-12-24 (iteration 342): the car's drive light, no shadow caster.
    SpotLight* driveLight;          // 0x1f18: ShadowCaster (new 0x178, ctor 0x4ba5a0)
    ModelObject* shadowTyre[4];        // 0x1f1c
    ModelObject* obj1f2c;              // 0x1f2c
    SpringFollower trunkSpring;        // 0x1f30: state 0x1e (250.0, 3.5, 0.1 set by the ctor)
    SpringFollower hoodSpring;         // 0x1f4c: state 0x1f
    ModelObject* hoodCrash;            // 0x1f68
    ModelObject* trunkCrash;           // 0x1f6c
    RawMatrix hoodMatrix;              // 0x1f70: state 0x20
    RawMatrix trunkMatrix;             // 0x1fb0: state 0x21
    ModelObject* shadowBody;           // 0x1ff0
    ModelObject* wipers;               // 0x1ff4
#if 0 // 2026-12-15 (iteration 239): MeshSet (OwnedSet retired)
    OwnedSet* set1ff8;                 // 0x1ff8
#endif
    MeshSet*  wiperAnim;               // 0x1ff8
    int rainy;                         // 0x1ffc
    float wiperPhase;                  // 0x2000: 0..1, the position in the wiper cycle
    // 2026-12-24 (iteration 341): the rain on the windows and on the body (were ModelObject* obj2004 / obj2008; Car::LoadRainDrops creates them).
    class WindowRain* windowRain;      // 0x2004
    class CarRain* bodyRain;           // 0x2008
    ModelObject* interior;             // 0x200c: interiorLo or interiorHi (SetCockpitView)
    ModelObject* interiorLo;           // 0x2010
    ModelObject* interiorHi;           // 0x2014
    ModelObject* driverBody;           // 0x2018
    ModelObject* driverHead;           // 0x201c
    ModelObject* leftArm;              // 0x2020
    ModelObject* rightArm;             // 0x2024
    ModelObject* coDriverBody;         // 0x2028
    ModelObject* coDriverHead;         // 0x202c
    Vec3 coDriverBodyPosition;         // 0x2030: state 0x22
    Vec3 coDriverHeadPosition;         // 0x203c: state 0x23
    ModelObject* steering;             // 0x2048: steeringLo or steeringHi (SetCockpitView)
    ModelObject* steeringLo;           // 0x204c
    ModelObject* steeringHi;           // 0x2050
    ModelObject* indicatorSpeed;       // 0x2054
    ModelObject* indicatorRpm;         // 0x2058
    Vec3 speedIndicatorAxis;           // 0x205c: state 0x24
    Vec3 rpmIndicatorAxis;             // 0x2068: state 0x25
    MeshSet* leftArmAnim;              // 0x2074: set2080 or set2084 (SetCockpitView)
    MeshSet* rightArmAnim;             // 0x2078: set2088 or set208c
    MeshSet* transmissionAnim;         // 0x207c: set2090 or set2094
#if 0 // 2026-12-15 (iteration 239): MeshSet (OwnedSet retired)
    OwnedSet* set2080;                 // 0x2080
    OwnedSet* set2084;                 // 0x2084
    OwnedSet* set2088;                 // 0x2088
    OwnedSet* set208c;                 // 0x208c
    OwnedSet* set2090;                 // 0x2090
    OwnedSet* set2094;                 // 0x2094
#endif
    MeshSet*  leftArmLo;               // 0x2080
    MeshSet*  leftArmHi;               // 0x2084
    MeshSet*  rightArmLo;              // 0x2088
    MeshSet*  rightArmHi;              // 0x208c
    MeshSet*  transmissionLo;          // 0x2090
    MeshSet*  transmissionHi;          // 0x2094
    float steerHalf;                   // 0x2098: the steering position, 0 left .. 1 right (0.5 after PlaceAt)
    float armLevel;                    // 0x209c: steerHalf, or the gear shift / handbrake movement while shifting
    float shiftProgress;               // 0x20a0: the gear change of a replayed car (SetState); UpdateVisuals moves the driver's hand by it
    int shifting;                      // 0x20a4: the hand is off the wheel (UpdateVisuals)
    float steeringNoise;               // 0x20a8: smoothed steering shake
    Vec3 driverSway;                   // 0x20ac: states 0x26..0x2a
    Vec3 cockpitCameraSway;            // 0x20b8: smoothed driver acceleration in car axes, 0..1; moves the cockpit camera
    Vec3 driverBodyPosition;           // 0x20c4
    Vec3 driverHeadPosition;           // 0x20d0
    Vec3 exhaustPos;                   // 0x20dc: ext_pipe01 location
    int hasExhaust;                    // 0x20e8: set when the model has ext_pipe01
    class ParallelShadow* parallelShadow; // 0x20ec: 0x330-byte ParallelShadow (ctor 0x4703c0)
#if 0 // 2026-12-15 (iteration 239): ChunkList (MeshHandleList retired)
    MeshHandleList meshes;             // 0x20f0: state 0x2b
#endif
    ChunkList meshes;                  // 0x20f0: state 0x2b
    WheelSpray spray;                  // 0x2100: state 0x2c (size 0x12c)
    TyreSmoke tyreSmoke;             // 0x222c: state 0x2d (size 0x12c)
    CarParticles dust;                 // 0x2358: state 0x2e (size 0x130)
    CarSparks sparks;                // 0x2488: state 0x2f (size 0x160)
    ExhaustSmoke exhaust;              // 0x25e8: state 0x30 (the class in exhaust_smoke.h is 0x12c, the object 0x160)
    BYTE exhaustTail[0x160 - 0x12c];
    SkidMarks skid[4];                 // 0x2748: state 0x31, stride 0x6558
#if 0 // 2026-12-15 (iteration 216): typed, the "no tracks drawn this step" flag of Car::BeginFrame / Update / EndFrame
    BYTE unk1bca8[0x1bcac - 0x1bca8];
#endif
    int tracksUpdated;                 // 0x1bca8: set when Update drew the tyre tracks this step; EndFrame draws them otherwise
#if 0 // 2026-12-15 (iteration 212): the weights are floats (UpdateSurfaceMix)
    int mix[4];                        // 0x1bcac: cleared by Reset
#endif
    float dirt[4];                     // 0x1bcac: cleared by Reset
    EmptyInts8 unk1bcbc;            // 0x1bcbc: state 0x32 (overlaps the mix floats written by Reset)
#if 0 // 2026-12-16 (iteration 246): the elements are the material list's Sprites
    std::vector<MaterialSprite*> vec1bcc4; // 0x1bcc4: state 0x33 (vector of part pointers)
    std::vector<MaterialSprite*> vec1bcd4; // 0x1bcd4: state 0x34 (vector of objects, SetVectorValue)
#endif
    std::vector<Sprite*> dirtMaterials; // 0x1bcc4: state 0x33 (vector of part pointers)
    std::vector<Sprite*> reflectiveMaterials; // 0x1bcd4: state 0x34 (vector of objects, SetVectorValue)
    class Texture* cubeMap;            // 0x1bce4: the environment map (shadowMode 2)
    int reflectionDetail;              // 0x1bce8: arg d
    int arg1bcec;                      // 0x1bcec: arg e
    CarWindow windowFront;               // 0x1bcf0
    CarWindow windowBack;                // 0x1bd00
    CarWindow windowLeft;                // 0x1bd10
    CarWindow windowRight;               // 0x1bd20
#if 0 // 2026-12-15 (iteration 213): superseded by the typed marker below
    void* marker;                      // 0x1bd30
#endif
    MaterialSprite* windowsMaterial;   // 0x1bd30: the "windows" material (unk38 = state, unk88 = colour)
    // 2026-12-24 (iteration 343): a texture and two texture effect numbers (RenderDevice::HasEffect); was int window[3]. Previous lines: commit 8124cf5a.
    Texture* windowTexture;            // 0x1bd34: windows_damaged of the interior
    int windowEffect[2];               // 0x1bd38: srcBlend of the windows with / without interior
    LightRec lightFrontLeft[3];        // 0x1bd40: state 0x35
    LightRec lightFrontRight[3];       // 0x1bd94: state 0x36
    LightRec lightRear[2];             // 0x1bde8: state 0x37
    LightRec lightBrake[2];            // 0x1be20: state 0x38
    LightRec lightReverse[2];          // 0x1be58: state 0x39
    Sprite* glowMaterial;              // 0x1be90 (deleted with ~Sprite + operator delete)
    Texture* lightTex[2];              // 0x1be94: lit, braking (2026-12-24, iteration 343: was lightsLit, lightsBraking)
    ModelObject* glow[8];              // 0x1be9c: virtual-deleted
    Sprite* flareMaterials[4];         // 0x1bebc: front, rear, brake, reverse flare sprites (LoadTextures)
#if 0 // 2026-12-15 (iteration 208): superseded by the typed members below
    void* player;                      // 0x1becc
    CarRecorder recorder;              // 0x1bed0: state 0x3a
#endif
    Player* player;                    // 0x1becc
    RecPool recorder;              // 0x1bed0: state 0x3a
    int replayMode;                    // 0x1befc
    unsigned int flags;                // 0x1bf00: arg g (bit 2: no sounds)
    // 2026-12-24 (iteration 343): SoundSlots (a SoundSource and a SampleHolder* each), read as SoundSlots through Slot(). fakematch: with
    // SoundSlot members Car::Car is 1 byte off (address operand order of one store; the order of the field symbols decides it).
    SoundSource slotSound0;            // 0x1bf04: states 0x3b..0x42 (eight separate members, not arrays)
    class SampleHolder* slotSurface0;
    SoundSource slotSound1;            // 0x1bf78
    class SampleHolder* slotSurface1;
    SoundSource slotSound2;            // 0x1bfec
    class SampleHolder* slotSurface2;
    SoundSource slotSound3;            // 0x1c060
    class SampleHolder* slotSurface3;
    SoundSource slotSound4;            // 0x1c0d4
    class SampleHolder* slotSurface4;
    SoundSlot& Slot(int k) { return ((SoundSlot*)&slotSound0)[k]; }
    SoundSource& CrashSound(int k) { return (&impactSound)[k]; }
    SoundSource impactSound;           // 0x1c148 (hard)
    SoundSource windowSmashSound;      // 0x1c1b8 (window)
    SoundSource lightSmashSound;       // 0x1c228 (light)
    Sample* crashSample[7];            // 0x1c298
    SoundLayer engineLayer[4];         // 0x1c2b4: state 0x43 (engine idle, 1-3)
    SoundLayer exhaustLayer[4];        // 0x1c4e4: state 0x44
    float throttleRpm;                 // 0x1c714
    Vec3 engineLoc;                    // 0x1c718: state 0x45
    Vec3 exhaustLoc;                   // 0x1c724: state 0x46
    int trunkLoose;                    // 0x1c730: cleared by the constructor
    int hoodLoose;                     // 0x1c734
#if 0 // 2026-12-15 (iteration 214): split out below (UpdateLights / RebuildLights)
    BYTE unk1c738[4];
#endif
    int noFrontLight;                  // 0x1c738: 1 when no front light is intact (UpdateLights), cleared by RebuildLights
#if 0 // 2026-12-15 (iteration 212): the wear values are floats (GetWheelDamage, GetState2)
    int wheelDamage[4];                // 0x1c73c: cleared by the constructor (loop)
#endif
    float wheelDamage[4];              // 0x1c73c: cleared by the constructor (loop)
    float damageBody;                  // 0x1c74c
    float damageEngine;                // 0x1c750
    float damageDriveshaft;            // 0x1c754
    float damageGearbox;               // 0x1c758
    CarSnapshot snapshot[3];           // 0x1c75c: state 0x47
    BYTE damageLatch[7];               // 0x1c900: warned once per part: body, zone1..3, brake, wheel, steering (finished follows)
    BYTE wrecked;                      // 0x1c907
    int messageId;                     // 0x1c908
    int messageTime;                   // 0x1c90c
    float maxStrength;                 // 0x1c910: strongest contact of the step
    DamageContact contacts[0x100];        // 0x1c914: state 0x48
    int contactCount;                  // 0x1f114: cleared by Reset
#if 0 // 2026-12-15 (iteration 212): named stuckState / stuckTime (DetectStuck, 0x468720)
    int unk1f118;                      // 0x1f118
#endif
    int stuckState;                    // 0x1f118: 0 none, 1..4 (DetectStuck, 0x468720)
#if 0 // (stuckTime, 2026-12-15 iteration 212: the old line)
    int unk1f11c;                      // 0x1f11c
#endif
    float stuckTime;                   // 0x1f11c: time in the stuck state
    int resetPoint;                    // 0x1f120: cleared by Reset
    int resetPointHistory[4];          // 0x1f124
    int resetPointHistoryIndex;        // 0x1f134
    int wrongWay;                      // 0x1f138
#if 0 // 2026-12-15 (iteration 212): DetectStuck / RespawnAtCheckpoint read it as a float
    int speedSq;                       // 0x1f13c: cleared by Reset
#endif
    float maxSpeedSq;                  // 0x1f13c: highest squared speed of the race so far; cleared by Reset
    float distanceToFinish;            // 0x1f140
    int passed;                        // 0x1f144: cleared by Reset
    int raceTime;                      // 0x1f148: cleared by Reset
    int dtMs;                          // 0x1f14c
    float dtSec;                       // 0x1f150
    int frameStartTime;                // 0x1f154
    // 2026-12-24 (iteration 348): was tracks, set by EnableTyreTracks (now SuspendEffects), which said the opposite.
    BYTE effectsSuspended;             // 0x1f158: 1 = effects, tyre tracks and contacts off; cleared by the constructor
    BYTE unk1f159[0x1f15c - 0x1f159];
    struct PaceNote* lastPaceNote;  // 0x1f15c: the zone whose sounds were queued last (UpdateSurfaceSound)
    TrailQueue queue;                  // 0x1f160: state 0x49 (dtor 0x4649f0)
    struct PaceNote* paceNoteRing[16]; // 0x1f208: the last 16 zones (UpdateSurfaceSound); cleared by PlaceAt
    int paceNoteRingHead;              // 0x1f248
    QueuedSpeech speechQueue[8];          // 0x1f24c: first int cleared by Reset
    int speechQueueHead;               // 0x1f2ac: cleared by Reset
#if 0 // 2026-12-15 (iteration 210): superseded by the nine named words below (CarSoundView of include/unk_4666a0.h, CarDamageView, the respawn and light views)
    int unk1f2b0[9];                   // 0x1f2b0: cleared by Reset
#endif
    int respawnSpeechTime;             // 0x1f2b0: race time of the last respawn speech (UpdateSounds, 5 s apart); cleared by Reset
    int hitSpeechTime;                 // 0x1f2b4: race time of the last hard-hit speech (5 s apart)
    int placeSpeechTime;               // 0x1f2b8: race time of the last speech near a stage point (10 s apart)
    int respawnCount;                  // 0x1f2bc: respawns this step (RespawnAtResetPoint; UpdateSounds speaks and clears it)
    int hardHits;                      // 0x1f2c0: contacts stronger than 15 this step (ProcessContacts)
    int windowBreaks;                  // 0x1f2c4: windows broken this step (window crash sound)
    int lightBreaks;                   // 0x1f2c8: lights broken this step (light crash sound)
    int hardCount;                     // 0x1f2cc: hard contact sounds requested this step
    int softCount;                     // 0x1f2d0: soft contact sounds requested this step
    Vec3 windowPos;                    // 0x1f2d4: states 0x4a..0x4d
    Vec3 hardPos;                      // 0x1f2e0
    int hardVolume;                    // 0x1f2ec
    Vec3 softPos;                      // 0x1f2f0
    int softVolume;                    // 0x1f2fc
    Vec3 lightPos;                     // 0x1f300 (ends at sizeof = 0x1f30c)
};

#define CAR_OFFSET(m) ((int)&((Car*)0)->m)
#ifdef RT_LAYOUT_CHECKS
typedef char Car_flare_check[CAR_OFFSET(flare) == 0x10ac ? 1 : -1];
typedef char Car_bodyVecB_check[CAR_OFFSET(centerOfMass) == 0x1044 ? 1 : -1];
typedef char Car_hasExhaust_check[CAR_OFFSET(hasExhaust) == 0x20e8 ? 1 : -1];
typedef char ModelObject_size_check[sizeof(ModelObject) == 0x12c ? 1 : -1];
typedef char Car_size_check[sizeof(Car) == 0x1f30c ? 1 : -1];
typedef char Car_wheel_check[CAR_OFFSET(wheel) == 0x28 ? 1 : -1];
typedef char Car_spring_check[CAR_OFFSET(spring) == 0xce8 ? 1 : -1];
typedef char Car_drive_check[CAR_OFFSET(drivetrain) == 0xdb8 ? 1 : -1];
typedef char Car_modelCache_check[CAR_OFFSET(modelCache) == 0xfa0 ? 1 : -1];
typedef char Car_materials_check[CAR_OFFSET(materials) == 0xfac ? 1 : -1];
typedef char Car_savedMaterials_check[CAR_OFFSET(savedMaterials) == 0xfd4 ? 1 : -1];
typedef char Car_smoothCoDriverAcceleration_check[CAR_OFFSET(smoothCoDriverAcceleration) == 0x1408 ? 1 : -1];
typedef char Car_placementQuery_check[CAR_OFFSET(placementQuery) == 0x1430 ? 1 : -1];
typedef char Car_nearbyQuery_check[CAR_OFFSET(nearbyQuery) == 0x1464 ? 1 : -1];
typedef char Car_savedRotation_check[CAR_OFFSET(savedRotation) == 0x1498 ? 1 : -1];
typedef char Car_tireSets_check[CAR_OFFSET(tireSets) == 0x1500 ? 1 : -1];
typedef char Car_tyreMat_check[CAR_OFFSET(tyreSurface) == 0x1680 ? 1 : -1];
typedef char Car_hitNormal_check[CAR_OFFSET(hitNormal) == 0x1e04 ? 1 : -1];
typedef char Car_hitPoint_check[CAR_OFFSET(hitPoint) == 0x1e54 ? 1 : -1];
typedef char Car_hitDepth_check[CAR_OFFSET(hitDepth) == 0x1e84 ? 1 : -1];
typedef char Car_dashPos_check[CAR_OFFSET(dashPos) == 0x1ed0 ? 1 : -1];
typedef char Car_follower_check[CAR_OFFSET(hoodSpring) == 0x1f4c ? 1 : -1];
typedef char Car_hood_check[CAR_OFFSET(hoodMatrix) == 0x1f70 ? 1 : -1];
typedef char Car_trunk_check[CAR_OFFSET(trunkMatrix) == 0x1fb0 ? 1 : -1];
typedef char Car_rpmIndicatorAxis_check[CAR_OFFSET(rpmIndicatorAxis) == 0x2068 ? 1 : -1];
typedef char Car_exhaustPos_check[CAR_OFFSET(exhaustPos) == 0x20dc ? 1 : -1];
typedef char Car_meshes_check[CAR_OFFSET(meshes) == 0x20f0 ? 1 : -1];
typedef char Car_spray_check[CAR_OFFSET(spray) == 0x2100 ? 1 : -1];
typedef char Car_tyreSmoke_check[CAR_OFFSET(tyreSmoke) == 0x222c ? 1 : -1];
typedef char Car_dust_check[CAR_OFFSET(dust) == 0x2358 ? 1 : -1];
typedef char Car_sparks_check[CAR_OFFSET(sparks) == 0x2488 ? 1 : -1];
typedef char Car_exhaust_check[CAR_OFFSET(exhaust) == 0x25e8 ? 1 : -1];
typedef char Car_skid_check[CAR_OFFSET(skid) == 0x2748 ? 1 : -1];
typedef char Car_unk1bcbc_check[CAR_OFFSET(unk1bcbc) == 0x1bcbc ? 1 : -1];
typedef char Car_dirtMaterials_check[CAR_OFFSET(dirtMaterials) == 0x1bcc4 ? 1 : -1];
typedef char Car_reflectiveMaterials_check[CAR_OFFSET(reflectiveMaterials) == 0x1bcd4 ? 1 : -1];
typedef char Car_windowRight_check[CAR_OFFSET(windowRight) == 0x1bd20 ? 1 : -1];
typedef char Car_lightFL_check[CAR_OFFSET(lightFrontLeft) == 0x1bd40 ? 1 : -1];
typedef char Car_lightFR_check[CAR_OFFSET(lightFrontRight) == 0x1bd94 ? 1 : -1];
typedef char Car_lightRear_check[CAR_OFFSET(lightRear) == 0x1bde8 ? 1 : -1];
typedef char Car_lightBrake_check[CAR_OFFSET(lightBrake) == 0x1be20 ? 1 : -1];
typedef char Car_lightReverse_check[CAR_OFFSET(lightReverse) == 0x1be58 ? 1 : -1];
typedef char Car_glow_check[CAR_OFFSET(glow) == 0x1be9c ? 1 : -1];
typedef char Car_recorder_check[CAR_OFFSET(recorder) == 0x1bed0 ? 1 : -1];
typedef char Car_flags_check[CAR_OFFSET(flags) == 0x1bf00 ? 1 : -1];
typedef char Car_sound4_check[CAR_OFFSET(slotSound4) == 0x1c0d4 ? 1 : -1];
typedef char Car_crash2_check[CAR_OFFSET(lightSmashSound) == 0x1c228 ? 1 : -1];
typedef char Car_layer0_check[CAR_OFFSET(engineLayer) == 0x1c2b4 ? 1 : -1];
typedef char Car_layer1_check[CAR_OFFSET(exhaustLayer) == 0x1c4e4 ? 1 : -1];
typedef char Car_snapshot_check[CAR_OFFSET(snapshot) == 0x1c75c ? 1 : -1];
typedef char Car_history_check[CAR_OFFSET(contacts) == 0x1c914 ? 1 : -1];
typedef char Car_queue_check[CAR_OFFSET(queue) == 0x1f160 ? 1 : -1];
typedef char Car_vec1f300_check[CAR_OFFSET(lightPos) == 0x1f300 ? 1 : -1];
typedef char Car_tireWidth_check[CAR_OFFSET(tireWidth) == 0x10f8 ? 1 : -1];
typedef char Car_frontBump_check[CAR_OFFSET(frontBump) == 0x11b8 && CAR_OFFSET(rearRebound) == 0x1290 ? 1 : -1];
typedef char Car_ffOffset_check[CAR_OFFSET(ffCenteringOffset) == 0x12b8 && CAR_OFFSET(wiper2Pivot) == 0x1328 ? 1 : -1];
typedef char Car_skipInput_check[CAR_OFFSET(skipInput) == 0x1334 && CAR_OFFSET(throttle) == 0x1338 ? 1 : -1];
typedef char Car_tractionMask_check[CAR_OFFSET(tractionMask) == 0x1ec4 && CAR_OFFSET(meters) == 0x1ec8 ? 1 : -1];
typedef char Car_unk1c73c_check[CAR_OFFSET(wheelDamage) == 0x1c73c && CAR_OFFSET(damageBody) == 0x1c74c ? 1 : -1];
typedef char Car_unk2074_check[CAR_OFFSET(leftArmAnim) == 0x2074 && CAR_OFFSET(steeringNoise) == 0x20a8 && CAR_OFFSET(steering) == 0x2048 ? 1 : -1];
typedef char Car_unk1f158_check[CAR_OFFSET(effectsSuspended) == 0x1f158 && CAR_OFFSET(rainy) == 0x1ffc && CAR_OFFSET(interior) == 0x200c ? 1 : -1];
typedef char Car_stage_check[CAR_OFFSET(stageRef) + 0x14 == 0x14fc && CAR_OFFSET(cockpit) == 0x1eb4 ? 1 : -1];
typedef char CarSpring_size_check[sizeof(CarSpring) == 0x34 ? 1 : -1];
typedef char LightRec_size_check[sizeof(LightRec) == 0x1c ? 1 : -1];
typedef char CarLamp_size_check[sizeof(CarWindow) == 0x10 ? 1 : -1];
typedef char Wheel_size_check[sizeof(Wheel) == 0x330 ? 1 : -1];
typedef char SoundSource_size_check[sizeof(SoundSource) == 0x70 ? 1 : -1];
#endif

#endif
