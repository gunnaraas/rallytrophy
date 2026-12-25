// Types for 0x41fc60 (car body contact impulse resolution). Layouts from pseudocode; see analysis/range-409690.md.
// Formerly include/unk_41fc60.h.
#ifndef CAR_BODY_IMPULSE_H
#define CAR_BODY_IMPULSE_H
#include "shared_tri_collector.h"
// 2026-12-19 (iteration 277): ImpContact is the CarBody's BodyElem (include/unk_41b9e0.h: the one 0x50-byte contact record) and ImpStage was
// the Stage (bounce = StageScene::elasticity 0x29c, grip = Stage::bodyFriction 0x42c, surfaceActive = Stage::sparks 0x4cc, include/stage.h /
// unk_40c830.h; speedThreshold = Car::damageSpeedMin): ResolveContacts / Respond read the real classes. Old text:
#if 0
struct ImpContact {                   // 0x50-byte contact record at body+0x238
    int active;                       // 0x00
    char u4[8];
    float pt[3];                      // 0x0c
    float n[3];                       // 0x18
    float v[3];                       // 0x24
    float imp[3];                     // 0x30 clipped velocity impulse
    char pad[0x50 - 0x3c];
};
struct ImpStage {                     // object passed as param_1 (stage+0x1080 = speed threshold)
    char unk0[0x29c];
    float bounce[40];                 // 0x29c: per-surface bounce factor (indexed by the triangle's surface id)
    char unk33c[0x42c - 0x33c];
    float grip[40];                   // 0x42c: per-surface grip factor
    int surfaceActive[40];            // 0x4cc: per-surface flag
    char unk56c[0x1080 - 0x56c];
    float speedThreshold;             // 0x1080
#if 0 // 2026-12-19 (iteration 272): unused: CarBody::ResolveContacts 0x41fc60 calls the real Car::AddContact 0x459890 (its first argument is
      // the Car: speedThreshold 0x1080 is Car::damageSpeedMin); the surface tables above are the Stage's (RespBody::Respond). Old line:
    void AddContact(float* p, float* n, float strength);  // 0x459890
#endif
};
#endif
#endif
