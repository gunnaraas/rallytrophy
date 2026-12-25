/* Tyre marks SkidMarks (0x4741a0-0x474c4f, vtable 0x4e2014, 0x6558 bytes): one
 * object per wheel, 4 embedded in a Car at +0x2748. A ring of 128 (64 at
 * quality 1, 32 at 0) quads. Map: analysis/range-4741a0.md section 2.1.
 * Include after rallytrophy.h, race.h and car_particles.h. */
// Formerly include/unk_4741a0.h.
#ifndef SKID_MARKS_H
#define SKID_MARKS_H

// One tyre-mark quad (0xc8 bytes); the implicit ctor/dtor (0x474480/0x4744d0)
// are the EH vector callbacks of the ring array.
struct SkidSegment {
    Vec3 start;                        // 0x00: near edge centre
    Vec3 end;                          // 0x0c: far edge centre (the wheel position)
    SceneVertex v[4];                 // 0x18: a+side, a-side, b-side, b+side
};

// 2026-12-20 (iteration 283): the frustum is ViewFrustum (include/unk_4ba440.h: Init 0x4ba620, TestBounds 0x4ba9d0, planes
// FrustumPlane) and the sphere argument the SceneBounds TestBounds takes (the same 0x30 bytes: centre c at 0x18, radius d at 0x24,
// flags at 0x2c). Old lines (6fad110):
#if 0
// One clip plane (normal and distance); arrays of it go through the EH vector iterators.
struct SkidPlane {
    SkidPlane() {}
    ~SkidPlane() {}
    float v[4];
};

// Sphere argument of the visibility test (0x30 bytes, a local of Render).
struct SkidSphere {
    SkidSphere() {}
    ~SkidSphere() {}
    BYTE unk0[0x18];
    float center[3];                   // 0x18
    float radius;                      // 0x24
    BYTE unk28[4];
    BYTE flag;                         // 0x2c
    BYTE unk2d[3];
};

// The view-frustum test helper Render builds over the device (0x118 bytes);
// implicit ctor/dtor (the dtor is 0x465460).
class SkidFrustum {
public:
    void Init(RenderDevice* device);   // 0x4ba620
    int Test(SkidSphere* sphere);      // 0x4ba9d0
    SkidPlane planesA[6];              // 0x00
    SkidPlane planesB[6];              // 0x60
    const float* view;                 // 0xc0
    BYTE unkc4[0x118 - 0xc4];
};
#endif

// 2026-12-15 (iteration 237): the base is SceneNode (EffectBase was its stand-in): unk8 is SceneNode::id, flags 0xcc is boundsA.flags,
// the name at 0x114 is SceneNode::name. Old lines:
#if 0
class SkidMarks : public EffectBase {
#endif
class SkidMarks : public SceneNode {
public:
    SkidMarks();                       // 0x4741a0 (scalar deleting dtor 0x474460)
    ~SkidMarks();                      // 0x474520
    void SetQuality(int q);            // 0x474590
    void Reset();                      // 0x4745c0
    void Expire();                     // 0x474600
    void AddSegment(Vec3* pos, Vec3* axis, Vec3* fallback, float alpha, int id); // 0x4746b0
    virtual void Render(RenderDevice* device, Camera* camera); // 0x474a80
    virtual void Draw(RenderDevice* device, Camera* camera, class DrawQueue* queue) { Render(device, camera); } // slot 6 (0x477080, folded)

#if 0 // 2026-12-15 (iteration 237): SceneNode members (id, boundsA.flags, name)
    BYTE unk4[4];
    int unk8;                          // 0x08
    BYTE unkc[0xcc - 0xc];
    BYTE flags;                        // 0xcc
    BYTE unkcd[0x114 - 0xcd];
    BYTE nameStorage[0x10];            // 0x114: std::string name = "SkidMark" (constructed by the base)
    std::string& Name() { return *(std::string*)nameStorage; }
#endif
    int capacity;                      // 0x124: 0x80 >> (2 - quality)
    int quality;                       // 0x128
    void* texture;                     // 0x12c
    int active;                        // 0x130: a current segment exists
    int linked;                        // 0x134: it continues the previous one
    int head;                          // 0x138: ring index of the current segment
    int count;                         // 0x13c
    int markKind;                      // 0x140
    float fullWidth;                   // 0x144: 0.4
    float width;                       // 0x148: 0.2, half width of the mark
    float lastLength;                  // 0x14c: length of the current segment
    SkidSegment* cur;                      // 0x150
    SkidSegment* prev;                     // 0x154
    SkidSegment seg[128];                  // 0x158
};

#endif
