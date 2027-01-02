// CarBody, the rigid body of a car (Car+0x24).
#ifndef CAR_BODY_H
#define CAR_BODY_H
#include <string>
#include <windows.h>
#include "scene_object.h"
#include "raw_vec3.h"
#include "cross_product.h"

#include "mesh_list.h"
struct MeshNode;

struct ColHolder;                       // collision model holder at body+0x234

// A contact of the body (0x50 bytes), filled by the collision tests and consumed by Respond and ResolveContacts.
struct BodyContact {                       // 0x50-byte record of the array at body+0x238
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

// The orientation quaternion of the body. Init builds it from the rotation, ToMatrix writes it back to
// SceneNode::local.
struct Quat {                           // 0x14c: orientation of the body
    // The four numbers are also an array, which Car::PhysicsStep needs for the match.
    union {
        struct { float x, y, z, w; };
        float v[4];
    };
    ~Quat() {}
    Quat& operator*=(const Quat& b)
    {
        float x_ = w * b.x + x * b.w + z * b.y - y * b.z;
        float y_ = w * b.y + y * b.w + x * b.z - z * b.x;
        float z_ = w * b.z + z * b.w + y * b.x - x * b.y;
        float w_ = w * b.w - x * b.x - y * b.y - z * b.z;
        x = x_;
        y = y_;
        z = z_;
        w = w_;
        return *this;
    }
    Quat& operator*=(float k)
    {
        x *= k;
        y *= k;
        z *= k;
        w *= k;
        return *this;
    }
    Quat& operator+=(const Quat& b)
    {
        x += b.x;
        y += b.y;
        z += b.z;
        w += b.w;
        return *this;
    }
    void Init(const SceneTransform* rot); // 0x4b5140: from the rotation matrix
    void ToMatrix(float* m);            // 0x4b5240: rotation part of the matrix
};


// The rigid body of a car.
class CarBody : public ModelObject {
public:
    CarBody(const ModelObject* proto, float mass, const Vec3* inertiaIn, const Vec3* centreIn); // 0x41bab0
    virtual ~CarBody();                 // 0x41bd70
    void SetPrincipalInertia(Vec3 s);    // 0x420490
    void UpdateInertia();                // 0x41bed0: invInertiaWorld from the rotation and principalInertia
    void IntegrateRotation();                // 0x41c540
    // 0x41d7d0: body against body; records contacts on this (and on other if flag)
    int CollideWith(CarBody* other, int flag);
    // 0x41fc60: turns contacts into force2 / torque2, reports damage to car
    void ResolveContacts(class Car* car, void* unused);
    // 0x41ca70: box against the query's triangles; returns 2 if there are contacts
    int Collide(struct TriCollector* query, int unused);
    // 0x41ef60: impulses and friction of the contacts, damage to the car
    void Respond(class Car* car, class Stage* stage, int flag);
    void UpdateDerived();               // 0x41c390: centre, momentum-derived velocities after a state change
    void SetCollision(ModelObject* part);  // 0x41c920
    void SetSignCollision(ModelObject* part); // 0x41c990
    void SetCheckpointCollision(ModelObject* part); // 0x41ca00
    void Reset();                       // 0x41be00
    void Integrate();                   // 0x41c010
    void Damp(float a, float b);        // 0x41c220
    class Vec3 SpinVelocityAt(const class Vec3& point); // 0x4204f0: velocity of a world point from the rotation alone
    // Applies the force f at the world point p: adds it to the body force, and f x (p - centre) to the torque.
    void AddForceAt(const Vec3& f, const Vec3& p)
    {
        Vec3 arm;
        force += f;
        arm = p;
        arm -= centre;
        torque += CrossProduct(f, arm);
    }
    // The body's right, up and forward axes (rows 0 to 2 of SceneNode::local). The accessors matter for the match.
    Vec3& Right() { return local.Row(0); }
    Vec3& Up() { return local.Row(1); }
    Vec3& Forward() { return local.Row(2); }
    static unsigned int PlaneMask(const float* planes, const float* p); // 0x41ba60

    float mass;                         // 0x12c
    float invMass;                      // 0x130
    float Mass() const { return mass; }        // Wheel::UpdateForces reads Mass and InvMass.
    float InvMass() const { return invMass; }
    // StageSign::Step needs these accessors for the match.
    Vec3& GetPosition() { return position; }
    const Vec3& GetVelocity() const { return vel; }
    const Vec3& GetAngularVelocity() const { return angVel; }
    ColHolder* GetAttach() const { return attach; }
    // fakematch: 2027-01-02: only Car::PhysicsStep needs the setter; with `b->dt = dt` 12 bytes of it differ.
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
    Vec3 centerOfMass;                  // 0x218: offset of the center of mass in car axes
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
    Vec3 workPos, workNormal;     // 0x26c, 0x278
};
#endif
