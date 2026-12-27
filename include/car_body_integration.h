// Car rigid-body integration and collision-model setup (0x41c390-0x41ca6f) plus the Vec3 helpers at 0x4203b0-0x42044f.
// Formerly include/unk_41c390.h.
#include "race.h"

// 2026-12-15 (iteration 218): CollisionPart (a model part: its id at 0xa4 is SceneNode::boundsA.a.y), CollisionModel (ColHolder, include/unk_419f00.h),
// Quat (include/unk_41b9e0.h, the body's 0x14c orientation) and PhysBody (CarBody, include/unk_41b9e0.h) are retired.
// 2026-12-24 (iteration 341): Raw3 retired (no user left). Previous lines: commit 14e29c31.
