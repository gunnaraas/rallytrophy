// Car body vs. triangle-list collision (0x41ca70). Layouts inferred from pseudocode.
#ifndef UNK_41CA70_H
#define UNK_41CA70_H
#include <string>
#include "unk_481390.h"
#include "unk_419f00.h"

// 2026-12-15 (iteration 233): CTri is Tri (include/unk_418570.h, which now has these fields). Old text:
#if 0
struct CTri {                   // collision triangle, 0x40 bytes (same as Tri with the marks filled in)
    float c[3];                 // 0x00 bounding sphere centre
    float r;                    // 0x0c
    short id;                   // 0x10
    unsigned short sel;         // 0x12
    CTri* next;                 // 0x14
    Vec3 n;                     // 0x18 plane normal
    float d;                    // 0x24 plane distance
    TVert* v[3];                // 0x28
    int* e[3];                  // 0x34 shared edge cells (generation marks)
};
#endif

// 2026-12-19 (iteration 276): CBox was the ColHolder (include/unk_419f00.h: model = p, mn / mx / ctr / rad = box.a / b / c / d); its only
// user was ColBody (retired below). Old text:
#if 0
struct CBox {                   // object at body+0x234 (0x34 bytes)
    ColModel* model;            // 0x00
    float mn[3];                // 0x04
    float mx[3];                // 0x10
    float ctr[3];               // 0x1c
    float rad;                  // 0x28
};
#endif

// 2026-12-19 (iteration 277): CHit is the CarBody's BodyElem (include/unk_41b9e0.h); its last user, CarBody::CollideWith 0x41d7d0, records
// into elems. Old text:
#if 0
struct CHit {                   // 0x50-byte contact record (array at body+0x238)
    char p0[8];
#if 0 // 2026-12-15 (iteration 233): Tri
    CTri* tri;                  // 0x08
#endif
    Tri* tri;                   // 0x08
    Vec3 pt;                    // 0x0c
    Vec3 n;                     // 0x18
    Vec3 v;                     // 0x24 contact velocity (body-vs-body, 0x41d7d0)
    char p30[0x50 - 0x30];
};
#endif

// 2026-12-15 (iteration 224): operator*(float, const Vec3&) 0x420430 is declared once, in include/vec3.h. Old line:
#if 0
Vec3 operator*(float k, const Vec3& v); // 0x420430
#endif
struct CPMask { static unsigned int Mask(const float* planes, const float* p); }; // 0x41ba60

struct CPlane {                 // plane with empty ctor/dtor (eh vector ctor 0x4c11f4 / dtor 0x4c1116)
    Vec3 n;
    float d;
    CPlane() {}
    ~CPlane() {}
};

struct Tri3 {                   // 0x34-byte triangle helper (0x4b5920)
    char data[0x34];
    Tri3() {}
    ~Tri3() {}
    void Init(const float* a, const float* b, const float* c, const float* n, float d); // 0x4b5920
    int Overlap(const float* a, const float* b, const float* c, const float* n, float d); // 0x4b59b0
    float EdgeDist(const float* a, const float* b, float* out, float* nrm);       // 0x4b6800
};

extern struct HashMap g_edgePairs;   // edge-pair set (src/unk_41b9e0.cpp) [0x508510]

// 2026-12-19 (iteration 276): ColBody was a view of the CarBody (include/unk_41b9e0.h): Collide 0x41ca70 is CarBody::Collide (pos =
// position, ax / ay / az = local rows, box = attach, hits = elems, nHits = contactCount). Old text:
#if 0
class ColBody {                 // the car rigid body (CarBody in unk_41b9e0.h)
public:
    char u0[0x14];
    Vec3 pos;                   // 0x14
    Vec3 ax;                    // 0x20
    float p2c;
    Vec3 ay;                    // 0x30
    float p3c;
    Vec3 az;                    // 0x40
    char u4c[0x234 - 0x4c];
    CBox* box;                  // 0x234
    CHit* hits;                 // 0x238
    int nHits;                  // 0x23c
    int Collide(TriCollector* q, int unused); // 0x41ca70 (thiscall, ret 8; the second argument is 0 at both call sites)
};
#endif
#endif
