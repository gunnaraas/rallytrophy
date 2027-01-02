#ifndef STAGE_BASE_H
#define STAGE_BASE_H
// Scene node references, camera zones and track points of a stage.
#include <vector>
#include <string>
#include "race.h"
#include "scene_object.h"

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

// A point of the recorded track (Stage::trackPoints, written by AddPoint).
// History: analysis/history/headers.md
struct TrackPoint {
    // Must stay written out for the match.
    TrackPoint& operator=(const TrackPoint& o)
    {
        matrix = o.matrix;
        distance = o.distance;
        index = o.index;
        return *this;
    }
    SceneTransform matrix;                // 0x00
    float distance;                       // 0x40
    int index;                            // 0x44
};
#endif
