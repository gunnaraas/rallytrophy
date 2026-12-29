/* Car rigid body (Car+0x24, vtable 0x4e140c): ctor 0x41bab0, dtor 0x41bd70, integrator 0x41c010. See analysis/range-409690.md. */
#ifndef CAR_BODY_H
#define CAR_BODY_H
#include <string>
#include <windows.h>
#include "scene_object.h"
#include "raw_vec3.h"
#include "cross_product.h"

#include "mesh_list.h"
struct MeshNode;

struct ColHolder;                       // collision model holder at body+0x234 (include/col_model.h, ctors 0x41b7f0 / 0x41b8c0, dtor 0x41b990)

// The body's contact record: CarBody::Collide 0x41ca70 fills tri / pt / n, CollideWith 0x41d7d0 also v, Respond
// 0x41ef60 reads them and writes active / v / imp / f / dir / len, ResolveContacts 0x41fc60 reads
// pt / n / v and writes active / v / imp. One 0x50-byte layout.
struct BodyContact {                       // 0x50-byte contact record of the array at body+0x238 (ctor 0x490ad0, empty)
    int active;                         // 0x00: set by Respond and ResolveContacts when the contact closes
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

#include "model_object.h"

// The body's orientation quaternion: Init (0x4b5140) builds it from the rotation, ToMatrix (0x4b5240) writes it
// back to SceneNode::local.
struct Quat {                           // 0x14c: orientation quaternion of the body (empty destructor: an EH state in the ctor)
    // The four numbers are also an array: Car::PhysicsStep saves and restores them by index (the inline budget there
    // needs the index nodes).
    union {
        struct { float x, y, z, w; };
        float v[4];
    };
    ~Quat() {}
    void Init(const SceneTransform* rot); // 0x4b5140: from the rotation matrix
    void ToMatrix(float* m);            // 0x4b5240: rotation part of the matrix
};


// CarBody is a ModelObject. The ctor's EH map (states 1..21: 0x134 .. 0x224, 0x244, 0x250, 0x25c, 0x26c, 0x278) has
// no state for 0x14 / 0x20 and gives 0x244 (not 0x240) and two 12-byte members at 0x26c / 0x278 (new 0x284).
class CarBody : public ModelObject {
public:
    CarBody(const ModelObject* proto, float mass, const Vec3* inertiaIn, const Vec3* centreIn); // 0x41bab0
    virtual ~CarBody();                 // 0x41bd70
    void SetPrincipalInertia(Vec3 s);    // 0x420490 (the caller passes a copy)
    void UpdateInertia();                // 0x41bed0: invInertiaWorld from the rotation and principalInertia
    void IntegrateRotation();                // 0x41c540
    int CollideWith(CarBody* other, int flag);  // 0x41d7d0: triangle model vs the other body's; records contacts on this (and on other if flag)
    void ResolveContacts(class Car* car, void* unused); // 0x41fc60: the recorded contacts into force2 / torque2, damage reports to car
    int Collide(struct TriCollector* query, int unused); // 0x41ca70: box vs the query's triangles; contacts into `contacts`, 2 if any
    void Respond(class Car* car, class Stage* stage, int flag); // 0x41ef60: impulses / friction of the recorded contacts, damage to the car
    void UpdateDerived();               // 0x41c390: centre, momentum-derived velocities after a state change
    void SetCollision(ModelObject* part);  // 0x41c920
    void SetSignCollision(ModelObject* part); // 0x41c990
    void SetCheckpointCollision(ModelObject* part); // 0x41ca00
    void Reset();                       // 0x41be00
    void Integrate();                   // 0x41c010
    void Damp(float a, float b);        // 0x41c220
    class Vec3 SpinVelocityAt(const class Vec3& point); // 0x4204f0: velocity of a world point from the rotation alone (out of line, hidden return pointer)
    // Applies the force f at the world point p: adds it to the body force, and f x (p - centre) to the torque.
    void AddForceAt(const Vec3& f, const Vec3& p)
    {
        Vec3 arm;
        force += f;
        arm = p;
        arm -= centre;
        torque += CrossProduct(f, arm);
    }
    // The body's right and forward axes, rows 0 and 2 of SceneNode::local. Through a member accessor the spawn cores
    // add them in the original's operand order (the same expression written at the call site flips an x add of
    // CarParticles::SpawnCoreD / SpawnCoreE).
    Vec3& Right() { return local.Row(0); }
    // fakematch (2026-12-20, iteration 280): Up() is declared for the reactor settlement of the view retirement (with RenderDevice's
    // SetPaused / SetupFrustum / DrawImage, include/rallytrophy.h): SaveGame::LoadSlot 0x44d6a0's tie needs the count; the row is real
    // (src/car_physics.cpp and src/car_body.cpp read local.m[4] as the body's up axis).
    Vec3& Up() { return local.Row(1); }
    Vec3& Forward() { return local.Row(2); }
    static unsigned int PlaneMask(const float* planes, const float* p); // 0x41ba60

    float mass;                         // 0x12c
    float invMass;                      // 0x130
    float Mass() const { return mass; }        // both read by Wheel::UpdateForces
    float InvMass() const { return invMass; }
    // Inferred inline call sites of StageSign::Step 0x40a850 (vector::size stays a call there); the names are ours.
    Vec3& GetPosition() { return position; }
    const Vec3& GetVelocity() const { return vel; }
    const Vec3& GetAngularVelocity() const { return angVel; }
    ColHolder* GetAttach() const { return attach; }
    void SetTimeStep(float seconds) { dt = seconds; }
    Vec3 principalInertia;               // 0x134
    Vec3 invPrincipalInertia;           // 0x140
    Quat orientation;                   // 0x14c
    SceneTransform invInertiaWorld;     // 0x15c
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
    Vec3 centerOfMass;                  // 0x218: offset of the centre of mass in car axes
    Vec3 centre;                  // 0x224
    float depth;                        // 0x230
    ColHolder* attach;                  // 0x234
    BodyContact* contacts;                 // 0x238
    unsigned int contactCount;          // 0x23c
    float maxImpact;                    // 0x240
    Vec3 hitPos;                  // 0x244
    Vec3 hitImpulse;              // 0x250
    Vec3 hitNormal;               // 0x25c
    float bestWork;                     // 0x268
    Vec3 workPos, workNormal;     // 0x26c, 0x278 (ctor EH states 20 / 21; new 0x284)
};
#endif
