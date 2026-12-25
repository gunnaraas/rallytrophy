// Two file-scope float constants derived from a fade fraction (0x47c3d0-0x47c45f);
// nothing reads them in the shipped binary. Map: analysis/range-478870.md.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"

// 2026-12-24 (iteration 348): the constants of an emitter whose functions the linker dropped: nothing in the image reads them (`extern` keeps them
// without a reader). The six at the end have the shape of the ranges in car_particles.cpp (slip, speed, second slip: from, to); the names follow from
// that and from the neighbours, they are inferences.
extern const float kUnusedSpriteCell = 0.0625f;      // 0x4e2290
extern const float kUnusedSpriteHalf = 0.5f;         // 0x4e2294
static const float kFadeFraction = 0.3f; // 0x4e2298
extern const float kUnusedSlipLow = 1.0f;            // 0x4e229c
extern const float kUnusedSlipHigh = 4.0f;           // 0x4e22a0
extern const float kUnusedSpeedLow = 5.0f;           // 0x4e22a4
extern const float kUnusedSpeedHigh = 40.0f;         // 0x4e22a8
extern const float kUnusedSlip2Low = 4.0f;           // 0x4e22ac
extern const float kUnusedSlip2High = 35.0f;         // 0x4e22b0

float g_inverseFadeFraction = 1.0f / kFadeFraction;  // 0x563f5c
float g_inverseFadeRemainder = 1.0f / (1.0f - kFadeFraction);  // 0x563f58

// Compiler-generated: the dynamic initialiser wrapper and body of each float.

// FUNCTION: RALLYTROPHY 0x47c3d0
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x47c3e0
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x47c400
// SYMBOL: _$E22

// FUNCTION: RALLYTROPHY 0x47c410
// SYMBOL: _$E21

// Module end: the STL header statics guard and its atexit registration.

// FUNCTION: RALLYTROPHY 0x47c430
// SYMBOL: _$E29

// FUNCTION: RALLYTROPHY 0x47c450
// SYMBOL: _$E28
