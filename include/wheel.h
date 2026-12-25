/* Wheel (0x46c2c0-0x46d6ef, vtable 0x4e1ee8, 0x330 bytes): one tyre of a Car, an EffectBase-derived object with a
 * "tire" model child. Map: analysis/range-46a8a0.md section 4. The Car's real wheel array is at Car+0x28 (stride
 * 0x330); the CarWheel in race.h is the tail view of each wheel from wheel+0x298.
 * Include after rallytrophy.h, race.h and car_particles.h. */
// Formerly include/unk_46c2c0.h.
#ifndef WHEEL_H
#define WHEEL_H

#include <string.h>

class Wheel;

// 2026-12-24 (iteration 340): WheelNameString had no user left (the names in Car::Car are assigned as std::string). Previous lines: commit 14e29c31.
// 2026-12-15 (iteration 207): the Wheel header's own name WheelTyreSurface (it was TyreSurface, renamed by a #define in unk_45e480.h;
// car_setup.h has a different type of that name).

// 4x4 matrix with an empty constructor and destructor (the steering and spin matrices of UpdateSpinMatrix, and the
// tire object's matrix).
// 2026-12-15 (iteration 231): RawMatrix derives from SceneTransform (include/scene_object.h), which owns the 16 floats (making RawMatrix a typedef
// of SceneTransform flips FUN_004a2440, LoadSlot, SnowFall and LoadConfig: their tie follows the symbol count, which the merge changes); AIDriver's rotation matrix is a RawMatrix and is passed on to
// Vec3::operator*(const SceneTransform&) as one. Old text:
#include "scene_object.h"
#if 0
struct RawMatrix {
    RawMatrix() {}
    ~RawMatrix() {}
    void SetIdentity()
    {
        m[1] = m[2] = m[3] = 0.0f;
        m[4] = m[6] = m[7] = 0.0f;
        m[8] = m[9] = m[11] = 0.0f;
        m[12] = m[13] = m[14] = 0.0f;
        m[0] = m[5] = m[10] = m[15] = 1.0f;
    }
    void FromAxisAngle(const Vec3& axis, float angle); // 0x4b5760
    void FromEuler(float rx, float ry, float rz);      // 0x4b5670
    void Multiply(const RawMatrix* a, const RawMatrix* b); // 0x4b5540: this = a * b
    float m[16];
};
#endif
// fakematch: 2026-12-15 (iteration 231 merge): RawMatrix and SceneTransform are one class in the original (0x4b5760 FromAxisAngle,
// 0x4b55e0 Multiply act on the same 16 floats); the derived shape is chosen because the typedef (methods moved onto
// SceneTransform) flips FUN_004a2440, LoadSlot, SnowFall and LoadConfig (declaration-count reactors). Unify when a real residue is found.
// 2026-12-15 (iteration 232): unified: RawMatrix is SceneTransform, which declares the four methods below (include/scene_object.h). Old text:
typedef SceneTransform RawMatrix;
#if 0
struct RawMatrix : SceneTransform {
    RawMatrix() {}
    ~RawMatrix() {}
    void SetIdentity()
    {
        m[1] = m[2] = m[3] = 0.0f;
        m[4] = m[6] = m[7] = 0.0f;
        m[8] = m[9] = m[11] = 0.0f;
        m[12] = m[13] = m[14] = 0.0f;
        m[0] = m[5] = m[10] = m[15] = 1.0f;
    }
    void FromAxisAngle(const Vec3& axis, float angle); // 0x4b5760
    void FromEuler(float rx, float ry, float rz);      // 0x4b5670
    void Multiply(const RawMatrix* a, const RawMatrix* b); // 0x4b5540: this = a * b
};
#endif

// 2026-12-15 (iteration 237): the tire is a ModelObject (include/model_object.h: ctor 0x4a6890, dtor 0x4a6cb0, 0x12c bytes): TireMeshes is its
// MeshList (Load 0x4a66e0 is MeshList::Insert(mesh, 0)) and triangle cache, flags 0x08 is SceneNode::id, matrix is SceneNode::local, SetParent
// is SceneNode::AttachTo, vf2 is slot 2 (SceneNode::Slot2), the name is SceneNode::name. Old text:
#if 0
// Mesh container of the tire model (8 bytes at wheel+0x258).
struct TireMeshes {
    void Load(const char* name, int flags); // 0x4a66e0
    int a, b;
};

// The embedded "tire" model object (0x12c bytes at wheel+0x134, ctor 0x4a6890, dtor 0x4a6cb0).
class TireObject {
public:
    TireObject();                      // 0x4a6890
    virtual ~TireObject();             // 0x4a6cb0
    virtual void vf1();
    virtual void vf2();                // slot 2: called by Wheel::LoadModel
    void SetParent(Wheel* wheel);      // 0x4b2b30
    BYTE unk4[4];
    int flags;                         // 0x08: 0x7f
    BYTE unkc[0x20 - 0xc];
    RawMatrix matrix;                  // 0x20: wheel+0x154, rewritten by UpdateSpinMatrix
    BYTE unk60[0x114 - 0x60];
    BYTE nameStorage[0x10];            // 0x114: std::string, wheel+0x248
    std::string& Name() { return *(std::string*)nameStorage; }
    TireMeshes meshes;                 // 0x124: wheel+0x258
};
#endif

// The tyre/surface parameter block a wheel points at (Wheel+0x2b0); floats only.
struct WheelTyreSurface {
    float rollingResistance;           // 0x00: load * value is a braking force on the spin
    float inducedDrag;                 // 0x04: scales abs(sin(alpha) * latForce), a torque against the spin
    float pneumaticTrail;              // 0x08: scales the lateral Pacejka output
    float pneumaticOffset;             // 0x0c: scales the argument of the lateral Pacejka curve
    // 2026-12-24 (iteration 342): names after tire.ini (x = sideways, z = along the wheel, c = camber); in the comments below "lateral stiffness" of 0x10 is the longitudinal one, "longitudinal stiffness" of 0x28 the camber one, and 0x1c / 0x20 are the lateral stiffness.
    // 2026-12-25 (iteration 350): the comments of 0x10 and 0x28 are corrected.
    float lonStiffnessSquare, lonStiffnessLinear; // 0x10, 0x14: load-dependent term of the longitudinal stiffness
    float p18;
    float latStiffnessMax;             // 0x1c: peak factor of the lateral force
    float latStiffnessLoad;            // 0x20: reference load of the peak curve
    float p24;
    float camberStiffnessSquare, camberStiffnessLinear; // 0x28, 0x2c: load-dependent term of the camber stiffness
    float lonFriction, lonFrictionPerLoad; // 0x30, 0x34: longitudinal peak, linear in the load
    float latFriction, latFrictionPerLoad; // 0x38, 0x3c: lateral peak, linear in the load
};

// The part of the car body (Car+0x24) the tyre forces read and write.
// 2026-12-24 (iteration 343): WheelBody is retired (nothing uses it; it was a partial copy of the CarBody). Previous lines: commit 8124cf5a.

// 2026-12-15 (iteration 207): CrossProduct is the one in include/cross_product.h (cross product a x b, cdecl, hidden return pointer).
#include "cross_product.h"
#if 0 // 2026-12-15 (iteration 207): superseded, kept for its comment
Vec3 CrossProduct(const Vec3& a, const Vec3& b); // cross product a x b (cdecl, hidden return pointer)
#endif
// 2026-12-15 (iteration 224): operator*(float, const Vec3&) 0x420430 is declared once, in include/vec3.h. Old line:
#if 0
Vec3 operator*(float k, const Vec3& v); // 0x420430 (cdecl, hidden return pointer)
#endif

// 2026-12-15 (iteration 237): the base is SceneNode (EffectBase was its stand-in): unk8 is SceneNode::id, position (0x14) is SceneNode::position,
// axle / up / forward (0x20 / 0x30 / 0x40) are the rows of SceneNode::local, the name is SceneNode::name. LoadModel takes the tyre mesh (the
// Car constructor passes tyre[i]->meshes.At(0)). Old lines:
#if 0
class Wheel : public EffectBase {
public:
    Wheel();                           // 0x46c2c0
    virtual ~Wheel();                  // 0x46c420 (scalar deleting dtor 0x46c400)
    void LoadModel(const char* name);  // 0x46c480
#endif
class Wheel : public SceneNode {
public:
    Wheel();                           // 0x46c2c0
    virtual ~Wheel();                  // 0x46c420 (scalar deleting dtor 0x46c400)
    void LoadModel(const MeshModel* mesh); // 0x46c480
    void UpdateSpinMatrix(float dt);   // 0x46c550
    void Reset();                      // 0x46c6b0
    void UpdateForces();               // 0x46c790
    void IntegrateSpin(float dt);      // 0x46d5d0

#if 0 // 2026-12-15 (iteration 237): SceneNode members (id, position, the rows of local, name)
    BYTE unk4[4];
    int unk8;                          // 0x08: zeroed by the ctor
    BYTE unkc[0x14 - 0xc];
    float position[3];                 // 0x14: relative to the body
    float axle[3];                     // 0x20: wheel axes (UpdateForces)
    BYTE unk2c[4];
    float up[3];                       // 0x30
    BYTE unk3c[4];
    float forward[3];                  // 0x40
    BYTE unk4c[0x114 - 0x4c];
    BYTE nameStorage[0x10];            // 0x114: std::string name = "tire null obj" (constructed by the base)
    std::string& Name() { return *(std::string*)nameStorage; } // 2026-12-15 (iteration 222): was WheelNameString&
#endif
#if 0 // 2026-12-15 (iteration 216): ScenePoint (the vector class the original's pivot copy and the sweep code use)
    Vec3 vec124;                       // 0x124 (empty ctor/dtor: EH unwind entry 1)
#endif
    Vec3 suspensionTop;          // 0x124 (empty ctor/dtor: EH unwind entry 1): the wheel pivot on the body
    Car* car;                          // 0x130: owner
#if 0 // 2026-12-15 (iteration 237): ModelObject
    TireObject tire;                   // 0x134 (size 0x12c): model object
#endif
    ModelObject tire;                  // 0x134 (size 0x12c): the tyre model ("tire mesh")
    float groundClearance;             // 0x260: 0.3
    float tireRadius;                  // 0x264
    float TireRadius() const { return tireRadius; } // 2026-12-20 (iteration 280): the particle spawners read it through this accessor (was ParticleWheel::Radius(): `fld radius` first, kept across the subtraction)
    float rollRadius;                  // 0x268: radius-like factor, loaded from 0x264 by UpdateForces
    float invRadius;                   // 0x26c
    float inertia;                     // 0x270: wheel inertia (divisor in IntegrateSpin)
    float invInertia;                  // 0x274
    float tireMass;                    // 0x278
    // 2026-12-25 (iteration 355): only cleared, never read.
    float unk27c;                      // 0x27c
    float brakingTorque;               // 0x280: brake torque
    float spin;                        // 0x284: angular velocity
    float lonSlipVelocity;             // 0x288
    float latSlipVelocity;             // 0x28c
    float LonSlipVelocity() const { return lonSlipVelocity; } // 2026-12-20 (iteration 280): accessors of the particle spawners (were ParticleWheel::SlipA / SlipB)
    float LatSlipVelocity() const { return latSlipVelocity; }
    float angle;                       // 0x290: spin angle
    float combinedSlip;                /* combined slip (UpdateForces) */                        // 0x294
    int active;                        // 0x298: CarWheel.active
    // 2026-12-24 (iteration 348): was touching; the wheel has a driven axle (it says nothing about the ground, that is active).
    int driven;                        // 0x29c: CarWheel.touching: the wheel is driven (ground contact is active)
    float brakeDamage;                 // 0x2a0
    // 2026-12-24 (iteration 342): no angle: the steering damage 0..1, which tilts the wheel by up to 5 degrees.
    float steerDamage;                 // 0x2a4: steer angle in units of 5 degrees
    // 2026-12-20 (iteration 280): side is the wheel's index on the car (Car::Car sets wheel[i].side = i; UpdateForces flips the lateral force for 2 / 3, the
    // particle spawners test 1 / 2; ParticleWheel::mode / ParticleCar::surfaceKind were views of it).
    int index;                         // 0x2a8
    // 2026-12-24 (iteration 341): accessors for the brake damage and the steering angle. Previous lines: commit a8c87605.
    float BrakeDamage() const { return brakeDamage; }
    float SteerDamage() const { return steerDamage; }
    void SetBrakeDamage(float damage) { brakeDamage = damage; }
    void SetSteerDamage(float damage) { steerDamage = damage; }
    float load;                        // 0x2ac
    // 2026-12-23 (iteration 319): InvRadius() added; Axle() / Up() / Forward() retired (they doubled SceneNode::local.Row(0 / 1 / 2)). Previous lines: commit 729ce7f3.
    float InvRadius() const { return invRadius; }
    float GetSlipAngle() const { return slipAngle; } // 2026-12-24 (iteration 344): inferred: Car::UpdateSounds copies the three values as an accessor's result; names ours
    float GetLonSlipSpeed() const { return lonSlipSpeed; }
    float GetLatSlipSpeed() const { return latSlipSpeed; }
    float Load() const { return load; } // UpdateForces reads the load through this accessor (each read is loaded before the rest of its expression)
    struct WheelTyreSurface* surface;                       // 0x2b0
#if 0 // 2026-12-15 (iteration 207): superseded (the type was TyreSurface), kept for its comment
    struct TyreSurface* surface;                       // 0x2b0
#endif
    Vec3 normal;                       // 0x2b4: (0, 1, 0)
    Vec3 params;                       // 0x2c0: x = 0.005, y = 2.0, z = 0
    Vec3 tireForce;                    // 0x2cc
    Vec3 dragForce;                    // 0x2d8
    float rollingResistance;           // 0x2e4
    float latRelaxRate;                // 0x2e8
    float lonRelaxRate;                // 0x2ec
    float lastLonVel;                  // 0x2f0
    float latSlipState;                // 0x2f4
    float lonSlipState;                // 0x2f8
    float slipAngle;                   // 0x2fc
    float lonSlipRatio;                // 0x300: CarWheel.value
    float lonSlipSpeed;                // 0x304
    float latSlipSpeed;                // 0x308
    // 2026-12-25 (iteration 355): only cleared, never read.
    float unk30c;                      // 0x30c
    float ffCentering;                 // 0x310
    float ffFriction;                  // 0x314
    float invFfFrictionLoad;           // 0x318: 0.0004
    float invFfCenteringLoad;          // 0x31c: 0.0004
    float ffFrictionOffset;            // 0x320: 1.5
    float ffCenteringOffset;           // 0x324: 2.0
    float roughness;                   // 0x328
    float driveShare;                  // 0x32c: drive torque share
};

#endif
