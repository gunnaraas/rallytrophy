// Car body vs. world contact response (0x41ef60). Contact record layout (0x50 bytes) inferred from pseudocode.
// Formerly include/unk_41ef60.h.
#ifndef CAR_BODY_RESPOND_H
#define CAR_BODY_RESPOND_H
#include "race.h"

// 2026-12-19 (iteration 276): RespBody was a view of the CarBody (include/unk_41b9e0.h; Respond 0x41ef60 is CarBody::Respond), RespContact
// its contact record (BodyElem, the same 0x50-byte layout) and RespCar the Car (limit = Car::damageSpeedMin 0x1080). Old text:
#if 0
struct RespContact {            // 0x50-byte contact record
    int active;
    int u1;
    char* tri;                  // triangle record (surface id at +0x10)
#if 0 // 2026-12-17 (iteration 253): these were float arrays; typed as Vec3 so RespBody::Respond needs no (Vec3*) casts
    float pt[3];                // 0x0c
    float n[3];                 // 0x18
    float v[3];                 // 0x24
    float imp[3];               // 0x30
    float dir[3];               // 0x40
#endif
    Vec3 pt;                    // 0x0c
    Vec3 n;                     // 0x18
    Vec3 v;                     // 0x24
    Vec3 imp;                   // 0x30
    float f;                    // 0x3c
    Vec3 dir;                   // 0x40
    float len;                  // 0x4c
};

struct RespCar {                // the part of the car Respond reads (Car+0x1080)
    char unk0[0x1080];
    float limit;                // 0x1080: impact limit
};

class RespBody {                // the car rigid body (see ColBody / PhysBody for other views)
public:
    char u0[0x14];
    Vec3 pos;                             // +0x14
    float m[12];                          // +0x20 rotation rows (stride 0x10)
    char u1[0x12c - 0x50];
    float mass;                           // +0x12c
    float invInertia;                     // +0x130
    char u2[0x15c - 0x134];
    float inertia[16];                    // +0x15c: inertia matrix (4x4)
    char u2b[0x1cc - 0x19c];
    Vec3 vel;                             // +0x1cc
    char u2c[0x1e4 - 0x1d8];
    Vec3 force;                           // +0x1e4
    Vec3 torque;                          // +0x1f0
    Vec3 force2;                          // +0x1fc
    Vec3 torque2;                         // +0x208
    float dt;                             // +0x214
    char u3[0x224 - 0x218];
    Vec3 centre;                          // +0x224
    char u3b[0x238 - 0x230];
    RespContact* contacts;                // +0x238 (0x50-byte records)
    unsigned int contactCount;            // +0x23c
    float maxImpact;                      // +0x240
    float hitPos[3];                      // +0x244
    float hitImpulse[3];                  // +0x250
    float hitNormal[3];                   // +0x25c
    float bestWork;                       // +0x268
    float workPos[3];                     // +0x26c
    float workNormal[3];                  // +0x278
    Vec3 FUN_004204f0(const Vec3& point); // 0x4204f0: velocity of a world point
    void FUN_0041c010();                  // 0x41c010: integrate / clear forces
    void Respond(void* car, void* stage, int flag); // 0x41ef60
};
#endif
#endif
