/* Exhaust smoke ExhaustSmoke (0x478020-0x47886f), an Effect embedded in a Car
 * at +0x25e8 (vtable 0x4e20fc, 0x160 bytes: no members beyond Effect).
 * Map: analysis/range-4741a0.md section 2.8.
 * Include after rallytrophy.h, race.h and car_particles.h. */
// Formerly include/unk_478020.h.
#ifndef EXHAUST_SMOKE_H
#define EXHAUST_SMOKE_H

class ExhaustSmoke : public Effect {
public:
    ExhaustSmoke();                    // 0x478080 (scalar deleting dtor 0x4780c0, dtor thunk 0x4780e0)
    ~ExhaustSmoke();                   // 0x4780e0
    void Update(float dt);             // 0x4780f0
    virtual void Render(RenderDevice* device, Camera* camera); // 0x478220
    virtual void Draw(RenderDevice* device, Camera* camera, class DrawQueue* queue) { Render(device, camera); } // slot 6 (0x477080, folded)
    void Emit(const Vec3* pos, const Vec3* vel, float throttle, float step, float age); // 0x4786a0
};

#endif
