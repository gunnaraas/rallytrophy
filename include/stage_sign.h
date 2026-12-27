#ifndef STAGE_SIGN_H
#define STAGE_SIGN_H
// Types for 0x40a7b0-0x40b4e0 helpers (layouts inferred from pseudocode).
#include "scene_object.h"
class CarBody;
class RaceMode;
class Stage;
// The owner's pos/mat are Vec3 / SceneTransform: the original's unwind states 0/1 destroy the members at this+0 and
// this+0xc with empty destructors (folded to 0x402c90).
// StageSign is a knockable stage prop. The Stage constructor 0x40c9b0 builds one for each "sign_" (CarBody of 150,
// box 250 x 200 x 250) and each "checkpoint" (25, 100 x 100 x 100) scene object of the stage model and keeps it in
// Stage::signs; Stage::SyncElements / SetRace / StepElements call Sync / SetRace / Step on each, Stage::CollectHandles
// draws its body. Step 0x40a850 is its physics step.
struct StageSign {
    Vec3 pos;
    SceneTransform mat;          // 0x0c
    // The Stage constructor stores 1.45 here for its signs and checkpoints, the constructor 0x40a680 clears it; the
    // body at 0x50 is the CarBody.
    float drag;                  // 0x4c: drag factor (1.45 from the Stage constructor): Step adds -(speed^2 * drag) along the velocity
    CarBody* body;               // 0x50: the rigid body (Stage::CollectHandles draws it)
    int active;                  // 0x54: awake: set by a car hit, cleared once settled or after 30 s
    RaceMode* race;              // 0x58: the race whose players' cars Step tests (SetRace)
    Stage* stage;                // 0x5c: the stage (SetRace; Step collects its collision meshes around the body)
    int m_60;                    // 0x60: cleared by Sync, not read by Step
    int time;                    // 0x64: ms since the last hit
    StageSign();                 // 0x40a680
    ~StageSign();                // original: FUN_0040a7b0
    void Sync();                 // original: FUN_0040a7f0
    void SetRace(RaceMode* race, Stage* stage); // original: FUN_0040a830
    void Step(int dt);           // original: FUN_0040a850 (was U40A850Prop::Fn)
};
#include "surface_zone.h"
#endif
