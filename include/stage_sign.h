#ifndef STAGE_SIGN_H
#define STAGE_SIGN_H
// StageSign: the signs and checkpoints of a stage that a car can knock over.
#include "scene_object.h"
class CarBody;
class RaceMode;
class Stage;
// A knockable stage prop. The Stage constructor 0x40c9b0 builds one for each "sign_" (CarBody of 150, box 250 x 200 x
// 250) and each "checkpoint" (25, 100 x 100 x 100) scene object of the stage model and keeps them in Stage::signs.
// Stage::ResetSignsAndAnimal, SetRace and StepSigns call Reset, SetRace and Step on each; Stage::CollectRoots draws the
// body.
struct StageSign {
    Vec3 pos;
    SceneTransform mat;          // 0x0c
    // The Stage constructor stores 1.45 here, the constructor 0x40a680 clears it.
    float drag;                  // 0x4c: drag factor (1.45 from the Stage constructor): Step adds -(speed^2 * drag)
                                 // along the velocity
    CarBody* body;               // 0x50: the rigid body (Stage::CollectRoots draws it)
    int active;                  // 0x54: awake: set by a car hit, cleared once settled or after 30 s
    RaceMode* race;              // 0x58: the race whose players' cars Step tests (SetRace)
    Stage* stage;                // 0x5c: the stage (SetRace; Step collects its collision meshes around the body)
    int m_60;                    // 0x60: cleared by Reset, not read by Step
    int time;                    // 0x64: ms since the last hit
    StageSign();                 // 0x40a680
    ~StageSign();                // 0x40a7b0
    void Reset();                // 0x40a7f0
    void SetRace(RaceMode* race, Stage* stage); // 0x40a830
    void Step(int dt);           // 0x40a850
};
#include "pace_note.h"
#endif
