// SkidMarks: the tire marks of one wheel (0x6558 bytes, vtable 0x4e2014). Each Car embeds four at +0x2748. The marks
// are a ring of 128 quads (64 at quality 1, 32 at 0). Include after rallytrophy.h, race.h and car_particles.h.
#ifndef SKID_MARKS_H
#define SKID_MARKS_H

// One tire-mark quad (0xc8 bytes). Its implicit constructor and destructor are at 0x474480 and 0x4744d0.
struct SkidSegment {
    Vec3 start;                        // 0x00: near edge center
    Vec3 end;                          // 0x0c: far edge center (the wheel position)
    SceneVertex v[4];                 // 0x18: a+side, a-side, b-side, b+side
};

class SkidMarks : public SceneNode {
public:
    SkidMarks();                       // 0x4741a0 (scalar deleting dtor 0x474460)
    ~SkidMarks();                      // 0x474520
    void SetQuality(int q);            // 0x474590
    void Reset();                      // 0x4745c0
    void Expire();                     // 0x474600
    void AddSegment(Vec3* pos, Vec3* axis, Vec3* fallback, float alpha, int id); // 0x4746b0
    virtual void Render(RenderDevice* device, Camera* camera); // 0x474a80
    virtual void Draw(RenderDevice* device, Camera* camera, class DrawQueue* queue) { Render(device, camera); } // 0x477080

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
