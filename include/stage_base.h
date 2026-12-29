#ifndef STAGE_BASE_H
#define STAGE_BASE_H
// Types for 0x414750-0x414fb0 (stage checkpoints / zones).
#include <vector>
#include <string>
#include "race.h"
#include "scene_object.h"

// Base of the 0x4e13d8 class: ctor 0x416df0, dtor 0x416e30 (other TU).
// An 8-byte reference to a scene node (vptr, node): Stage::Build news one for each loose object and the Stage
// constructor the StageDerived of each track block.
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

// The stage's camera zones are Camera objects: the type-3 (camera) parts of model 1.

// The matrix of a TrackPoint, a point of the recorded track (Stage::trackPoints, written by AddPoint).
// The matrix is the SceneTransform with an element-wise copy constructor and a block assignment:
// std::vector<TrackPoint>::insert (0x416a40) differs with a plain SceneTransform.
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
};
#endif
