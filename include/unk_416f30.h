/* Stage animals/props (M8, 0x416f30 group): prop array, bounds tree over triangles. */
#ifndef UNK_416F30_H
#define UNK_416F30_H
#include <windows.h>
#include <vector>
#include "scene_object.h"

struct PropPoint : ScenePoint {
    PropPoint() {}
    PropPoint(const PropPoint& o) : ScenePoint(o) {}
    __forceinline PropPoint& operator=(const PropPoint& o) { x = o.x; y = o.y; z = o.z; return *this; }
};
struct StageProp {                         // 0x24 bytes: a path segment (start, end; Load reads both), its length, nearest checkpoint
    PropPoint a;                           // implicit copy (std::_Construct 0x418220), operator= (0x418270), destructor
    PropPoint b;
    float length;
    int checkpoint;
    int flag;                              // 0x20
};

struct TriMesh;                            // collision triangle mesh (unk_418570.h)

struct NodeTag0 { ~NodeTag0() {} };
struct NodeTag : NodeTag0 { ~NodeTag() {} };
class BoundsNode : NodeTag {                         // 0x28 bytes: min/max box, two children, triangle index list
public:
    BoundsNode();                          // 0x4182e0 (zeroes 0x18..0x27)
    ~BoundsNode();                         // 0x418300 (frees both children)
    int PartitionAxis(int axis, const TriMesh* mesh); // 0x418370
    bool Split(const TriMesh* mesh);               // 0x418430
    float min[3];
    float max[3];
    BoundsNode* left;                      // 0x18
    BoundsNode* right;                     // 0x1c
    int count;                             // 0x20
    short* indices;                        // 0x24
};

class PropStage {
public:
    void Load();                           // 0x416f30
    void Reset();                          // 0x417430
    int NearSphere(const float* p, float r); // 0x417e60
    BYTE pad0[0x136c];
    int f136c, f1370, f1374;
    float cx, cy, cz;                      // 0x1378
    BYTE pad1[0x139c - 0x1384];
    int f139c;
    BYTE pad2[0x13a8 - 0x13a0];
    std::vector<StageProp> props;          // 0x13a8
    std::vector<void*> ptrs;               // 0x13b8
    BYTE pad3[0x13f4 - 0x13c8];
    int f13f4;
};
#endif
