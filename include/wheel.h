/* Wheel (0x46c2c0-0x46d6ef, vtable 0x4e1ee8, 0x330 bytes): one tyre of a Car, a SceneNode with a
 * "tire" model child. Map: analysis/range-46a8a0.md section 4. The Car's wheel array is at Car+0x28 (stride 0x330).
 * Include after rallytrophy.h, race.h and car_particles.h. */
#ifndef WHEEL_H
#define WHEEL_H

#include <string.h>

class Wheel;

#include "scene_object.h"
typedef SceneTransform RawMatrix;

// The tyre/surface parameter block a wheel points at (Wheel+0x2b0); floats only.
struct WheelTyreSurface {
    float rollingResistance;           // 0x00: load * value is a braking force on the spin
    float inducedDrag;                 // 0x04: scales abs(sin(alpha) * latForce), a torque against the spin
    float pneumaticTrail;              // 0x08: scales the lateral Pacejka output
    float pneumaticOffset;             // 0x0c: scales the argument of the lateral Pacejka curve
    // Names after tire.ini (x = sideways, z = along the wheel, c = camber).
    float lonStiffnessSquare, lonStiffnessLinear; // 0x10, 0x14: load-dependent term of the longitudinal stiffness
    float p18;
    float latStiffnessMax;             // 0x1c: peak factor of the lateral force
    float latStiffnessLoad;            // 0x20: reference load of the peak curve
    float p24;
    float camberStiffnessSquare, camberStiffnessLinear; // 0x28, 0x2c: load-dependent term of the camber stiffness
    float lonFriction, lonFrictionPerLoad; // 0x30, 0x34: longitudinal peak, linear in the load
    float latFriction, latFrictionPerLoad; // 0x38, 0x3c: lateral peak, linear in the load
};

// LoadModel takes the tyre mesh (the Car constructor passes tyre[i]->meshes.At(0)).
class Wheel : public SceneNode {
public:
    Wheel();                           // 0x46c2c0
    virtual ~Wheel();                  // 0x46c420 (scalar deleting dtor 0x46c400)
    void LoadModel(const MeshModel* mesh); // 0x46c480
    void UpdateSpinMatrix(float dt);   // 0x46c550
    void Reset();                      // 0x46c6b0
    void UpdateForces();               // 0x46c790
    void IntegrateSpin(float dt);      // 0x46d5d0

    Vec3 suspensionTop;          // 0x124 (empty ctor/dtor: EH unwind entry 1): the wheel pivot on the body
    Car* car;                          // 0x130: owner
    ModelObject tire;                  // 0x134 (size 0x12c): the tyre model ("tire mesh")
    float groundClearance;             // 0x260: 0.3
    float tireRadius;                  // 0x264
    float TireRadius() const { return tireRadius; } // the particle spawners read it through this accessor (`fld radius` first, kept across the subtraction)
    float rollRadius;                  // 0x268: radius-like factor, loaded from 0x264 by UpdateForces
    float invRadius;                   // 0x26c
    float inertia;                     // 0x270: wheel inertia (divisor in IntegrateSpin)
    float invInertia;                  // 0x274
    float tireMass;                    // 0x278
    // Only cleared, never read.
    float unk27c;                      // 0x27c
    float brakingTorque;               // 0x280: brake torque
    float spin;                        // 0x284: angular velocity
    float lonSlipVelocity;             // 0x288
    float latSlipVelocity;             // 0x28c
    float LonSlipVelocity() const { return lonSlipVelocity; } // accessors of the particle spawners
    float LatSlipVelocity() const { return latSlipVelocity; }
    float angle;                       // 0x290: spin angle
    float combinedSlip;                /* combined slip (UpdateForces) */                        // 0x294
    int active;                        // 0x298: 0 = no tyre forces (no ground contact)
    int driven;                        // 0x29c: 1 = driven by the drivetrain
    float brakeDamage;                 // 0x2a0
    float steerDamage;                 // 0x2a4: steering damage 0..1, which tilts the wheel by up to 5 degrees
    // The wheel's index on the car (Car::Car sets it; UpdateForces flips the lateral force for 2 / 3, the
    // particle spawners test 1 / 2).
    int index;                         // 0x2a8
    float BrakeDamage() const { return brakeDamage; }
    float SteerDamage() const { return steerDamage; }
    void SetBrakeDamage(float damage) { brakeDamage = damage; }
    void SetSteerDamage(float damage) { steerDamage = damage; }
    float load;                        // 0x2ac
    float InvRadius() const { return invRadius; }
    float GetSlipAngle() const { return slipAngle; } // inferred: Car::UpdateSounds copies the three values as an accessor's result; names ours
    float GetLonSlipSpeed() const { return lonSlipSpeed; }
    float GetLatSlipSpeed() const { return latSlipSpeed; }
    float Load() const { return load; } // UpdateForces reads the load through this accessor (each read is loaded before the rest of its expression)
    struct WheelTyreSurface* surface;                       // 0x2b0
    Vec3 normal;                       // 0x2b4: (0, 1, 0)
    Vec3 params;                       // 0x2c0: x = 0.005, y = 2.0, z = 0
    Vec3 tireForce;                    // 0x2cc
    Vec3 dragForce;                    // 0x2d8
    float rollingResistance;           // 0x2e4
    float latRelaxRate;                // 0x2e8: slip relaxation of latSlipState
    float lonRelaxRate;                // 0x2ec: slip relaxation of lonSlipState, 10 times latRelaxRate
    float lastLonVel;                  // 0x2f0
    float latSlipState;                // 0x2f4
    float lonSlipState;                // 0x2f8
    float slipAngle;                   // 0x2fc
    float lonSlipRatio;                // 0x300
    float lonSlipSpeed;                // 0x304
    float latSlipSpeed;                // 0x308
    // Only cleared, never read.
    float unk30c;                      // 0x30c
    float ffCentering;                 // 0x310
    float ffFriction;                  // 0x314
    float invFfFrictionLoad;           // 0x318: 0.0004
    float invFfCenteringLoad;          // 0x31c: 0.0004
    float ffFrictionOffset;            // 0x320: 1.5
    float ffCenteringOffset;           // 0x324: 2.0
    // fakematch: 2026-12-28 (iteration 365): this setter and the next two are ours and serve Car::Car only; with `1.0f / ffFrictionNominalLoad` there the divisor is not loaded first.
    void SetFfFrictionLoad(float load) { invFfFrictionLoad = 1.0f / load; }
    void SetFfCenteringLoad(float load) { invFfCenteringLoad = 1.0f / load; }
    // fakematch: 2026-12-28 (iteration 364): the accessor is ours and has one user; with the member read directly Car::PhysicsStep is 1988 bytes instead of 2002 (inline
    // budget, and the four values are loaded before the sum as an accessor's values are).
    float GroundClearance() const { return groundClearance; }
    void SetRadius(float value)
    {
        tireRadius = value;
        invRadius = 1.0f / value;
        float k = 1.0f / (value * 3.14159274f);
        latRelaxRate = k;
        lonRelaxRate = k * 10.0f;
    }
    float roughness;                   // 0x328
    float driveShare;                  // 0x32c: drive torque share
};

extern float g_physicsStep;            // length of the physics step in seconds (Car::dt) [0x50941c]
extern float g_physicsRate;            // 1 / g_physicsStep (Car::invDt) [0x509418]

#endif
