// Types for 0x41fc60 (car body contact impulse resolution). Layouts from pseudocode; see analysis/range-409690.md.
// Formerly include/unk_41fc60.h.
#ifndef CAR_BODY_IMPULSE_H
#define CAR_BODY_IMPULSE_H
#include "shared_tri_collector.h"
// 2026-12-19 (iteration 277): ImpContact is the CarBody's BodyElem (include/unk_41b9e0.h: the one 0x50-byte contact record) and ImpStage was
// the Stage (bounce = StageScene::elasticity 0x29c, grip = Stage::bodyFriction 0x42c, surfaceActive = Stage::sparks 0x4cc, include/stage.h /
// unk_40c830.h; speedThreshold = Car::damageSpeedMin): ResolveContacts / Respond read the real classes.
#endif
