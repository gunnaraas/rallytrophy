#ifndef STAGE_SIGN_H
#define STAGE_SIGN_H
// Formerly include/unk_40a7b0.h.
// Types for 0x40a7b0-0x40b4e0 helpers (layouts inferred from pseudocode).
#include "scene_object.h"
class CarBody;
class RaceMode;
class Stage;
// 2026-12-24 (iteration 339): U40Empty, which nothing uses any more, is retired. Previous line: commit aa0cbe30.
// 2026-12-15 (iteration 219, EH findings B): the owner's pos/mat are ScenePoint / SceneTransform: the original's unwind states 0/1
// destroy the members at this+0 and this+0xc with empty destructors (folded to 0x402c90).
// 2026-12-19 (iteration 273): U40A7B0Owner is StageSign: a knockable stage prop. The Stage constructor 0x40c9b0 builds one for each
// "sign_" (CarBody of 150, box 250 x 200 x 250) and each "checkpoint" (25, 100 x 100 x 100) scene object of the stage model and keeps it in
// Stage::signs; Stage::SyncElements / SetRace / StepElements call Sync / SetRace / Step on each, Stage::CollectHandles draws its body.
// Step 0x40a850 (the former U40A850Prop::Fn view, include/shared_tri_collector.h) is its physics step.
struct StageSign {
    Vec3 pos;
    SceneTransform mat;          // 0x0c
    // 2026-12-15 (iteration 240): the Stage constructor stores 1.45 here for its signs and checkpoints (was StSign::f4c, include/unk_40c9b0.h),
    // the constructor 0x40a680 clears it; the body at 0x50 is the CarBody.
    // 2026-12-19 (iteration 273): named from Step 0x40a850 (the U40A850Prop view's k / body / active / list / stage / time) and SetRace.
    float drag;                  // 0x4c: drag factor (1.45 from the Stage constructor): Step adds -(speed^2 * drag) along the velocity
    CarBody* body;               // 0x50: the rigid body (Stage::CollectHandles draws it)
    int active;                  // 0x54: awake: set by a car hit, cleared once settled or after 30 s
    RaceMode* race;              // 0x58: the race whose players' cars Step tests (SetRace)
    Stage* stage;                // 0x5c: the stage (SetRace; Step collects its collision meshes around the body)
    int m_60;                    // 0x60: cleared by Sync, not read by Step
    int time;                    // 0x64: ms since the last hit
    // 2026-12-19 (iteration 273): the class rename and Set58 -> SetRace (Stage::SetRace passes the race and itself).
    StageSign();                 // original: FUN_0040a680 (2026-12-15, iteration 240: was SceneXform::SceneXform, include/unk_409690.h)
    ~StageSign();                // original: FUN_0040a7b0
    void Sync();                 // original: FUN_0040a7f0
    void SetRace(RaceMode* race, Stage* stage); // original: FUN_0040a830
    void Step(int dt);           // original: FUN_0040a850 (was U40A850Prop::Fn)
};
// 2026-12-24 (iteration 336): U40B480 is SurfaceZone (include/surface_zone.h). Previous lines: commit f36ec135.
#include "surface_zone.h"
// 2026-12-24 (iteration 336): U40B4E0 was the TrailQueue (include/unk_40b560.h). Previous lines: commit f36ec135.
#endif
