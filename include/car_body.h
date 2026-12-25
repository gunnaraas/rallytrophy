/* Car rigid body (Car+0x24, vtable 0x4e140c): ctor 0x41bab0, dtor 0x41bd70, integrator 0x41c010. See analysis/range-409690.md. */
// Formerly include/unk_41b9e0.h.
#ifndef CAR_BODY_H
#define CAR_BODY_H
// 2026-12-14 (iteration 175): the full CarBody; src/unk_41b9e0.cpp (merged with the former unk_41c390.cpp) defines CARBODY_FULL_LAYOUT before including unk_481390.h, whose partial CarBody view (rest of the module users) stays hidden there.
#include <string>
#include <windows.h>
#include "scene_object.h"
#include "raw_vec3.h"

// 2026-12-14 (iteration 180): with one Texture layout in every TU the complete mesh_list.h include (iteration 179) flips LoadConfig 0x411600 again; the forward declaration is exact. Users of CarBody::Meshes() include mesh_list.h themselves.
// 2026-12-14 (iteration 181): with one RenderDevice layout the complete include is exact for LoadConfig again (and LoadSlot no longer needs its own).
#include "mesh_list.h"
struct MeshNode;

// 2026-12-15 (iteration 239): BodyAttach / BodyAttachRef were views of ColHolder (include/unk_419f00.h: dtor 0x41b990, Update 0x41b9e0) and
// its ColModel (FreeVerts 0x41b530); unused here since iteration 218. Old text:
#if 0
class BodyAttach {                      // object owned at body+0x234 (dtor 0x41b990)
public:
    ~BodyAttach();                      // 0x41b990
    void Update();                      // 0x41b530
};

struct BodyAttachRef {                  // holder whose first member points to a BodyAttach
    BodyAttach* p;
    void Update();                      // 0x41b9e0
};
#endif

struct ColHolder;                       // collision model holder at body+0x234 (include/col_model.h, ctors 0x41b7f0 / 0x41b8c0, dtor 0x41b990)

// 2026-12-19 (iteration 276): BodyElem is the body's contact record: CarBody::Collide 0x41ca70 fills tri / pt / n (CHit, include/unk_41ca70.h),
// CollideWith 0x41d7d0 also v, Respond 0x41ef60 reads them and writes active / v / imp / f / dir / len (RespContact, include/unk_41ef60.h),
// ResolveContacts 0x41fc60 reads active / pt / n / v / imp (ImpContact, include/unk_41fc60.h): one 0x50-byte layout. Old text:
#if 0
struct BodyElem {                       // 0x50-byte element of the array at body+0x238 (ctor 0x490ad0)
    BYTE data[0x50];
    BodyElem() {}
    ~BodyElem() {}
};
#endif
// 2026-12-24 (iteration 348): was BodyElem (one recorded contact of a CarBody). Previous lines: commit 136fa465.
struct BodyContact {                       // 0x50-byte contact record of the array at body+0x238 (ctor 0x490ad0, empty)
    int active;                         // 0x00: set by Respond when the contact closes
    int u4;                             // 0x04
    struct Tri* tri;                    // 0x08: the world triangle (its surface id selects the stage's grip / bounce)
    Vec3 pt;                            // 0x0c: contact point
    Vec3 n;                             // 0x18: contact normal
    Vec3 v;                             // 0x24: contact velocity
    Vec3 imp;                           // 0x30: clipped velocity impulse
    float f;                            // 0x3c: friction force
    Vec3 dir;                           // 0x40: sliding direction
    float len;                          // 0x4c: sliding speed
    BodyContact() {}
    ~BodyContact() {}
};

// 2026-12-15 (iteration 217): ModelBase was ModelObject (include/model_object.h, ctor 0x4a6890, dtor 0x4a6cb0, UpdateBoundsFromMesh 0x4a6dc0); CarBody derives from it. Old text:
#if 0
class ModelBase {                       // base initialiser 0x4a6890, destructor body 0x4a6cb0
public:
    ModelBase();
    virtual ~ModelBase();
    void CopyMeshTransform();           // 0x4a6dc0
    int p4;
    int id;                             // 0x08
    BYTE pad[8];
};
#endif
#include "model_object.h"

struct IV {                             // plain vector with inline ops (no destructor)
    float x, y, z;
    
    void operator+=(const IV& o) { x = o.x + x; y = o.y + y; z = o.z + z; }
    void Zero() { x = 0; y = 0; z = 0; }
};

inline IV Scale(const IV& v, float k) { IV r; r.x = v.x * k; r.y = v.y * k; r.z = v.z * k; return r; }
inline void ScaleBy(IV& v, float k) { v.x = k * v.x; v.y = k * v.y; v.z = k * v.z; }

// fakematch: 2026-12-15 (iteration 217): PlainMat4 is unused since CarBody::world became SceneNode::world; retiring it (-9 symbols in every TU)
// flips LoadConfig 0x411600 (the symbol-count tie of iteration 199, 6 bytes), so the declaration stays.
// 2026-12-15 (iteration 232): retired (unused); the reactors it held are settled with real declarations (NOTES iteration 232). Old text:
#if 0
struct PlainMat4 {                      // 4x4 float matrix without constructor or destructor
    float m[16];
};
#endif

// 2026-12-15 (iteration 217): Mat4 is SceneTransform (include/scene_object.h): CarBody::rot (0x20) is SceneNode::local, and Mul 0x4b5490 sits
// in the matrix TU (src/unk_4b5360.cpp) next to SceneTransform::Multiply 0x4b55e0. Old text:
#if 0
struct Mat4 {                           // 4x4 float matrix with the empty destructor (EH frame)
    float m[16];
    Mat4() {}
    ~Mat4() {}
    void Mul(const Mat4& o);            // 0x4b5490
};
#endif

// 2026-12-24 (iteration 340): DV3 (three dwords) was the Vec3. Previous lines: commit a8c87605.

struct FV3 {
    float x, y, z;
    ~FV3() {}
};

// 2026-12-15 (iteration 218): Mat4Src (0x14c sub-object, int v[4], Init 0x4b5140) and PhysBody's Quat (0x14c, x/y/z/w floats, ToMatrix 0x4b5240) are one
// object, the body's orientation quaternion: Init builds it from the rotation, ToMatrix writes it back to SceneNode::local. Old text:
#if 0
struct Mat4Src {                        // 0x14c sub-object, built from the rotation (0x4b5140)
    int v[4];
    ~Mat4Src() {}
#if 0 // 2026-12-15 (iteration 217): takes SceneTransform (was Mat4)
    void Init(const Mat4* rot);         // 0x4b5140
#endif
    void Init(const SceneTransform* rot); // 0x4b5140
};
#endif
struct Quat {                           // 0x14c: orientation quaternion of the body (empty destructor: an EH state in the ctor)
    float x, y, z, w;
    ~Quat() {}
    void Init(const SceneTransform* rot); // 0x4b5140: from the rotation matrix
    void ToMatrix(float* m);            // 0x4b5240: rotation part of the matrix
};


// 2026-12-15 (iteration 224): PtRot was the one vector class (include/vec3.h) under another name: 0x4b5850 is
// Vec3::operator*(const SceneTransform&), CarBody::up is a Vec3. Old text:
#if 0
struct PtRot {
    ~PtRot() {}                          // vector at body+0x218, rotated through 0x4b5850
    float x, y, z;
#if 0 // 2026-12-15 (iteration 217): takes SceneTransform (was Mat4)
    ScenePoint Rot(const Mat4* m); // 0x4b5850
#endif
    ScenePoint Rot(const SceneTransform* m); // 0x4b5850
};
#endif

// 2026-12-15 (iteration 217): CarBody is a ModelObject (SceneNode): pos / rot / world / box..boxC / meshHead / d128 are SceneNode::position / local /
// world / boundsA and ModelObject::meshes / triangleCache. The ctor's EH map (states 1..21: 0x134 .. 0x224, 0x244, 0x250, 0x25c, 0x26c, 0x278)
// has no state for 0x14 / 0x20 and gives 0x244 (not 0x240) and two 12-byte members at 0x26c / 0x278 (new 0x284). Old base line:
#if 0
class CarBody : public ModelBase {
#endif
class CarBody : public ModelObject {
public:
#if 0 // 2026-12-15 (iteration 218): proto is the model part (a ModelObject, whose first mesh the ctor inserts); scale / up are plain float triples
    CarBody(const CarBody* proto, float mass, const DWORD* scaleIn, const DWORD* upIn); // 0x41bab0
#endif
    CarBody(const ModelObject* proto, float mass, const RawVec3* scaleIn, const RawVec3* upIn); // 0x41bab0
    virtual ~CarBody();                 // 0x41bd70
    // 2026-12-24 (iteration 341): the scale is a Vec3 (was three dwords, DV3). Previous lines: commit a8c87605.
    void SetScale(Vec3 s);               // 0x420490 (the caller passes a copy)
    void UpdateInertia();                // 0x41bed0: inertia matrices from rotation and scale
    void IntegrateRotation();                // 0x41c540
#if 0 // 2026-12-19 (iteration 272): named (evidence at the definitions, src/unk_41b9e0.cpp); 0x41fc60's first argument is the Car (Car::ApplyCarCollisions passes
      // `this`; the body reads Car::damageSpeedMin and calls Car::AddContact), null from the prop collision code. Old lines:
    int FUN_0041d7d0(CarBody* other, int flag); // 0x41d7d0: body-vs-body collision
    void FUN_0041fc60(void* stage, void* unused); // 0x41fc60: contact impulses
#endif
    int CollideWith(CarBody* other, int flag);  // 0x41d7d0: triangle model vs the other body's; records contacts on this (and on other if flag)
    void ResolveContacts(class Car* car, void* unused); // 0x41fc60: the recorded contacts into force2 / torque2, damage reports to car
#if 0 // 2026-12-19 (iteration 275): named as their definitions (src/unk_41b9e0.cpp): 0x41ca70 tests the body's collision box against the
      // query's triangles (TriCollector: Car::PhysicsStep passes Car::vec1464, StageSign::Step the shared query) and records the contacts
      // at elems, returning whether any; 0x41ef60 answers them (impulses into force2 / torque2, called right after a hit with the
      // Car and its stage, or 0 and the Stage for a sign). Old lines:
    int FUN_0041ca70(void* query, int flag); // 0x41ca70 (defined as ColBody::Collide)
    void FUN_0041ef60(void* stage, void* owner, int flag); // 0x41ef60 (defined as RespBody::Respond)
#endif
#if 0 // 2026-12-19 (iteration 276): defined on this class (src/unk_41b9e0.cpp; the ColBody view retired); the query is the TriCollector
      // (Car::vec1464 / the StageSign query), the second argument is 0 at both call sites. Old line:
    int Collide(void* query, int flag); // 0x41ca70 (defined as ColBody::Collide, a view of this class)
#endif
    int Collide(struct TriCollector* query, int unused); // 0x41ca70: box vs the query's triangles; contacts into elems, 2 if any
#if 0 // 2026-12-19 (iteration 276): defined on this class (src/unk_41b9e0.cpp; the RespBody view retired); the first argument is the Car
      // (Car::PhysicsStep passes `this`, StageSign::Step 0). Old line:
    void Respond(void* car, void* stage, int flag); // 0x41ef60 (defined as RespBody::Respond, a view of this class)
#endif
#if 0 // 2026-12-19 (iteration 277): the stage is the Stage (Car::PhysicsStep passes stageRef.stage, StageSign::Step its stage; the body reads
      // the stage ini's per-surface Elasticity / BodyFriction / Sparks). Old line:
    void Respond(class Car* car, void* stage, int flag); // 0x41ef60: impulses / friction of the recorded contacts, damage to the car
#endif
    void Respond(class Car* car, class Stage* stage, int flag); // 0x41ef60: impulses / friction of the recorded contacts, damage to the car
    void UpdateDerived();               // 0x41c390: centre, momentum-derived velocities after a state change
    void SetCollision(ModelObject* part);  // 0x41c920
    void SetCollision2(ModelObject* part); // 0x41c990
    void SetCollision3(ModelObject* part); // 0x41ca00
    void Reset();                       // 0x41be00
    void Integrate();                   // 0x41c010
    void Damp(float a, float b);        // 0x41c220
#if 0 // 2026-12-15 (iteration 217): ModelObject::meshes
    MeshList& Meshes() { return *(MeshList*)&meshHead; }
#endif
#if 0 // 2026-12-19 (iteration 275): defined as this member (was BodyAxis::PointVel); it is angVel x (point - centre). Old line:
// 2026-12-25 (iteration 350): it is (point - centre) x angVel (CrossAsm(r, rel, angVel)).
    class Vec3 FUN_004204f0(const class Vec3& point); // 0x4204f0: world point -> body frame (out of line, hidden return pointer)
#endif
    class Vec3 PointVel(const class Vec3& point); // 0x4204f0: velocity of a world point (out of line, hidden return pointer)
    // 2026-12-20 (iteration 280): the body's right and forward axes, rows 0 and 2 of SceneNode::local (were ParticleBody::Right / Forward,
    // the particle spawners' view): through a member accessor the spawn cores add them in the original's operand order (the same
    // expression written at the call site flips the AddTo x add of CarParticles::SpawnCoreD / SpawnCoreE).
#if 0 // 2026-12-20 (iteration 281): the rows through SceneTransform::Row (include/scene_object.h). Old lines:
    Vec3& Right() { return *(Vec3*)&local.m[0]; }
#endif
    Vec3& Right() { return local.Row(0); }
    // fakematch (2026-12-20, iteration 280): Up() is declared for the reactor settlement of the view retirement (with RenderDevice's
    // SetPaused / SetupFrustum / DrawImage, include/rallytrophy.h): SaveGame::LoadSlot 0x44d6a0's tie needs the count; the row is real
    // (src/unk_45ad10.cpp and src/unk_41b9e0.cpp read local.m[4] as the body's up axis).
#if 0 // 2026-12-20 (iteration 281): the rows through SceneTransform::Row (include/scene_object.h). Old lines:
    Vec3& Up() { return *(Vec3*)&local.m[4]; }
    Vec3& Forward() { return *(Vec3*)&local.m[8]; }
#endif
    Vec3& Up() { return local.Row(1); }
    Vec3& Forward() { return local.Row(2); }
    static unsigned int PlaneMask(const float* planes, const float* p); // 0x41ba60

#if 0 // 2026-12-15 (iteration 217): inherited from SceneNode / ModelObject (see above)
    ScenePoint pos;                     // 0x14
    Mat4 rot;                           // 0x20
    PlainMat4 world;                    // 0x60: 4x4 world matrix (row vectors, translation in row 3); plain: a Mat4 would add an EH state
    IV box;                             // 0xa0: boxA/B of FUN_004ad1d0 (the box record starts 4 bytes earlier); plain vectors: a ScenePoint would add an EH state
    IV boxB;                            // 0xac (y at 0xb0)
    IV boxC;                            // 0xb8
    BYTE unkc4[0x124 - 0xc4];           // 2026-12-15 (iteration 216): a float margin here (boundsA radius, PlaceAt's sweep term) read through CarBody made PlaceAt 3617 bytes / 2287 differing, and the extra member moved LoadConfig: it stays a W7_Body view member
    MeshNode* meshHead;                 // 0x124: the MeshList of the model part (list head), see Meshes()
    DWORD d128;
#endif
    float mass;                         // 0x12c
    float invMass;                      // 0x130
    float Mass() const { return mass; }        // 2026-12-23 (iteration 318): both read by Wheel::UpdateForces
    float InvMass() const { return invMass; }
    // 2026-12-24 (iteration 343): inferred inline call sites of StageSign::Step 0x40a850 (vector::size stays a call there); the names are ours.
    Vec3& GetPosition() { return position; }
    const Vec3& GetVelocity() const { return vel; }
    const Vec3& GetAngularVelocity() const { return angVel; }
    ColHolder* GetAttach() const { return attach; }
    void SetTimeStep(float seconds) { dt = seconds; }
    Vec3 scale;                          // 0x134
    FV3 scaleInv;                       // 0x140
#if 0 // 2026-12-15 (iteration 218): Quat
    Mat4Src src14c;                     // 0x14c
#endif
    Quat orientation;                   // 0x14c
#if 0 // 2026-12-15 (iteration 217): SceneTransform (was Mat4)
    Mat4 inertia;                       // 0x15c
#endif
    SceneTransform inertia;             // 0x15c
    Vec3 linMom;                  // 0x19c
    Vec3 angMom;                  // 0x1a8
    Vec3 g1b4, g1c0;              // 0x1b4, 0x1c0
    Vec3 vel;                     // 0x1cc
    Vec3 angVel;                  // 0x1d8
    Vec3 force;                   // 0x1e4
    Vec3 torque;                  // 0x1f0
    Vec3 force2;                  // 0x1fc
    Vec3 torque2;                 // 0x208
    float dt;                           // 0x214
// 2026-12-15 (iteration 224): up is a Vec3 (PtRot retired). Old line:
#if 0
    PtRot up;                           // 0x218
#endif
    Vec3 centerOfMass;                  // 0x218: offset of the centre of mass in car axes
    Vec3 centre;                  // 0x224
#if 0 // 2026-12-15 (iteration 216): float depth (UpdateWheelContact's compress term, PlaceAt's base height)
    DWORD d230;
#endif
    float depth;                        // 0x230
#if 0 // 2026-12-15 (iteration 218): BodyAttach (dtor 0x41b990) is ColPtr / ColHolder (include/unk_419f00.h): SetCollision* construct a ColHolder here
    BodyAttach* attach;                 // 0x234
#endif
    ColHolder* attach;                  // 0x234
    BodyContact* contacts;                 // 0x238
#if 0 // 2026-12-15 (iteration 218): named by the prop collision code (src/unk_40a640.cpp, FUN_0041fc60 0x41fc60): the contact count of the records at elems
    DWORD d23c;
#endif
    unsigned int contactCount;          // 0x23c
#if 0 // 2026-12-15 (iteration 217): the ctor's EH map has a 12-byte member at 0x244 (not 0x240); Reset and PlaceAt clear the dword at 0x240
    DV3 d240;                           // 0x240
    DWORD d24c;
#endif
#if 0 // 2026-12-15 (iteration 218): FUN_0041fc60 compares it with the contact impulse (float): maxImpact; hitPos / hitImpulse / hitNormal are the last strongest contact
    DWORD d240;                         // 0x240
    DV3 d244;                           // 0x244
    ScenePoint g250, g25c;              // 0x250, 0x25c
#endif
    float maxImpact;                    // 0x240
    Vec3 hitPos;                  // 0x244
    Vec3 hitImpulse;              // 0x250
    Vec3 hitNormal;               // 0x25c
#if 0 // 2026-12-19 (iteration 276): named by Respond 0x41ef60: the strongest friction work of the step (a float) and its contact point /
      // normal (the ctor, Reset and Car::PhysicsStep clear bestWork). Old lines:
    DWORD d268;
    ScenePoint g26c, g278;              // 0x26c, 0x278 (ctor EH states 20 / 21; new 0x284)
#endif
    float bestWork;                     // 0x268
    Vec3 workPos, workNormal;     // 0x26c, 0x278 (ctor EH states 20 / 21; new 0x284)
};
#endif
