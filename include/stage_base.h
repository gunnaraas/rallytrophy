#ifndef STAGE_BASE_H
#define STAGE_BASE_H
// Formerly include/unk_414750.h.
// Types for 0x414750-0x414fb0 (stage checkpoints / zones); layouts inferred from pseudocode.
#include <vector>
#include <string>
#include "race.h"
#include "scene_object.h"

// Base of the 0x4e13d8 class: ctor 0x416df0, dtor 0x416e30 (other TU).
// 2026-12-15 (iteration 240): an 8-byte reference to a scene node (vptr, node): StageGrid::Build news it for each loose object
// (was GridRef, include/unk_40fcc0.h) and the Stage constructor the StageDerived of each track block (was StGridEntry,
// include/unk_40c9b0.h); both allocate 8 bytes.
class StageBase {
public:
    StageBase(SceneNode* node);           // 0x416df0
    virtual ~StageBase();                 // 0x416e30
    SceneNode* GetNode() const { return node; }
    SceneNode* node;                      // 0x04
};
class StageDerived : public StageBase {   // vtable 0x4e13d8
public:
    StageDerived(SceneNode* node);        // 0x4147f0
    ~StageDerived();                      // 0x414830, scalar deleting 0x414810
};

// 2026-12-25 (iteration 356): the class CpRecord, a stand-in for the deleting destructor 0x4147a0, is gone. Previous lines: commit 6ddca828.

// 2026-12-15 (iteration 236): ZoneInfo is the Camera (include/view_object.h): the stage's camera zones are the type-3 (camera) parts
// of model 1. pos = SceneNode::position, axisA / B / C = SceneNode::local rows, radius = farPlane (0x128), value = autoFov (0x130),
// always = flag (0x1c8).
// 2026-12-15 (iteration 234): ZoneStage is the Stage (Stage::FindCameraZone over Stage::cameraZones, include/stage.h).

// 0x48-byte reset point record with an (empty) destructor.
// 2026-12-15 (iteration 231, reverted): TrackPoint as `SceneTransform matrix; float distance; int index;` or with `Vec3 pos;` (+ drops the
// `*(Vec3*)p[i].pos` cast of TrackOwner::AddPoint, which stayed exact) moves Stage::NearestCheckpoint 0x414dc0 (the static `def` TrackPoint)
// 478 -> 488 bytes, 8 -> 251 differing: a member with a constructor changes the static initialisation, the original's TrackPoint
// has plain float members. Kept as it was:
// 2026-12-24 (iteration 343): the matrix is a class after all (element-wise copy constructor, memcpy assignment, empty destructor): with it std::vector<TrackPoint>::insert is
// 0x416a40 exactly, and S10Elem / S10Mat / S10Rec of src/unk_414fe0.cpp are gone. Only the static of NearestCheckpoint is plain floats (DefaultCheckpoint
// in src/unk_414fe0.cpp). Previous lines: commit 34835ac4.
// 2026-12-25 (iteration 355): it is the SceneTransform with that copy constructor and a block assignment. As a plain SceneTransform vector<TrackPoint>::insert differs.
struct TrackMatrix : SceneTransform {
    TrackMatrix() {}
    ~TrackMatrix() {}
    TrackMatrix(const TrackMatrix& o)
    {
        m[0] = o.m[0];
        m[1] = o.m[1];
        m[2] = o.m[2];
        m[3] = o.m[3];
        m[4] = o.m[4];
        m[5] = o.m[5];
        m[6] = o.m[6];
        m[7] = o.m[7];
        m[8] = o.m[8];
        m[9] = o.m[9];
        m[10] = o.m[10];
        m[11] = o.m[11];
        m[12] = o.m[12];
        m[13] = o.m[13];
        m[14] = o.m[14];
        m[15] = o.m[15];
    }
    TrackMatrix& operator=(const TrackMatrix& o) { memcpy(this, &o, sizeof(*this)); return *this; }
};
struct TrackPoint {
    TrackMatrix matrix;                   // 0x00
    float distance;                       // 0x40
    int index;                            // 0x44
    // 2026-12-24 (iteration 346): Destroy was the deleting destructor of CpRecord (0x4147a0); nothing called it. Previous lines: commit 0a468f49.
};
// 2026-12-15 (iteration 234): TrackVec is Stage::trackPoints (TrackPointVec, include/stage.h) and TrackOwner is the Stage (Stage::AddPoint); both.
// 2026-12-25 (iteration 361): TrackObj and TrackBody were the Car and its CarBody (Car::body 0x24, CarBody::world 0x60). Previous lines: commit a957b479.
// 2026-12-15 (iteration 234): StageResetLoader is the Stage (Stage::LoadReset, include/stage.h).
// 2026-12-15 (iteration 222): 0x414750 is std::string::_Freeze itself (instantiated in src/unk_40c790.cpp); the view is retired.
#endif
