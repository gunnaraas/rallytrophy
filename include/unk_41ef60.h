// Car body vs. world contact response (0x41ef60). Contact record layout (0x50 bytes) inferred from pseudocode.
#ifndef UNK_41EF60_H
#define UNK_41EF60_H
#include "unk_481390.h"

struct RespContact {            // 0x50-byte contact record
    int active;
    int u1;
    char* tri;                  // triangle record (surface id at +0x10)
    float pt[3];                // 0x0c
    float n[3];                 // 0x18
    float v[3];                 // 0x24
    float imp[3];               // 0x30
    float f;                    // 0x3c
    float dir[3];               // 0x40
    float len;                  // 0x4c
};

class RespBody {                // the car rigid body (see ColBody / PhysBody for other views)
public:
    char u0[0x14];
    float pos[3];                         // +0x14
    float m[12];                          // +0x20 rotation rows (stride 0x10)
    char u1[0x12c - 0x50];
    float mass;                           // +0x12c
    float invInertia;                     // +0x130
    char u2[0x214 - 0x134];
    float dt;                             // +0x214
    char u3[0x238 - 0x218];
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
