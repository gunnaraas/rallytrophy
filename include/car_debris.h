/* Ballistic car particle emitter CarEmitterC (0x47b4c0-0x47c3cf), embedded in a
 * Car at +0x2488 (vtable 0x4e2260, 0x160 bytes). Map: analysis/range-478870.md.
 * Include after rallytrophy.h, race.h and car_particles.h. */
// Formerly include/unk_47b4c0.h.
#ifndef CAR_DEBRIS_H
#define CAR_DEBRIS_H

// 2026-12-15 (iteration 233): ViewMat is SceneTransform (include/scene_object.h: SetInverseOf 0x472c90, Multiply(a, b) 0x4b5540; Transform
// had no caller).

// 2026-12-24 (iteration 348): was CarEmitterC; it emits only where the surface has the key Sparks.
class CarSparks : public Effect {
public:
    CarSparks();                     // 0x47b4c0
    ~CarSparks();                    // 0x47b550 (scalar deleting dtor 0x47b530)
    void Update(float dt);             // 0x47b560
    virtual void Render(RenderDevice* device, Camera* camera); // 0x47b730
    virtual void Draw(RenderDevice* device, Camera* camera, class DrawQueue* queue) { Render(device, camera); } // slot 6 (0x477080, folded)
    void Emit(const Vec3* origin, const Vec3* dir, float scale, float age); // 0x47bf80
    void SpawnOne(float cost, float scale, float age); // 0x47c1a0

    Vec3 axisA;                        // 0x12c: unit vector perpendicular to dir
    Vec3 axisB;                        // 0x138: dir x axisA
    Vec3 dir;                          // 0x144: emission direction
    Vec3 origin;                       // 0x150: emission origin
    float budget;                      // 0x15c: emission budget, 0.1 after Emit
};

#endif
