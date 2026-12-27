/* Car render transforms, lighting, shadow hook, surface mix and gauges (0x469630-0x46a89f).
 * Map: analysis/range-4666a0.md section 5. Include after race.h, rallytrophy.h and drivetrain.h.
 * The Car members are written against the raw views below (Car itself is not restructured). */
// Formerly include/unk_469630.h.
#ifndef CAR_RENDER_H
#define CAR_RENDER_H

// The ParallelShadow object at Car+0x20ec (vtable slot 5 renders it); only the entry points the car uses.
// 2026-12-24 (iteration 336): CarShadow was the ParallelShadow (include/unk_46fdf0.h). Previous lines: commit f36ec135.
#include "parallel_shadow.h"


// The shadow target embedded at Car+0x20f0.
// 2026-12-15 (iteration 237): the body is the CarBody and the radius its SceneNode::boundsA.d (a float, as ShadowUpdater::Update takes it).
// 2026-12-18 (iteration 265): CarShadowTarget is the ShadowUpdater (include/unk_4b9d30.h): its one member is ShadowUpdater::Update 0x4b9d30
// (body, camera, centre, radius), and the 16 bytes at 0x20f0 are its std::vector<ShadowMesh*>. The camera is the view that
// RaceMode::DrawShadows passes down through Car::UpdateLighting.
#include "shadow_updater.h"

// 2026-12-15 (iteration 207): RawVec3 is the one in include/raw_vec3.h.
#include "raw_vec3.h"
struct RawVec4 {
    RawVec4() {}
    RawVec4(float a, float b, float c, float d)
    {
        x = a;
        y = b;
        z = c;
        w = d;
    }
    float x, y, z, w;
};

// 2026-12-15 (iteration 237): SceneObject is SceneNode (IsCurrent 0x4b3030), RenderMesh / RenderMeshList are MeshModel (Refresh 0x4b95b0) /
// MeshList (At 0x4a6800), RenderMeshOwner is ModelObject (the hood / trunk crash parts) and RenderBody is the CarBody (Centre = boundsA.c,
// Radius = boundsA.d).

// Position and matrices of a body or of the caster copy at Car+0x1ff0 (also the per-wheel shadow lights at
// Car+0x1f1c).

// A node of the material list at Car+0xfac: next at +0, data at +8.
// 2026-12-24 (iteration 343): MaterialData is retired (nothing uses it; it was a partial copy of the Sprite). Previous lines: commit 8124cf5a.
// 2026-12-24 (iteration 343): MaterialNode is retired (nothing uses it; it was a partial copy of the material list's node). Previous lines: commit 8124cf5a.

// A coloured part (Car+0x2074..0x207c): the scene object at +0xc decides whether it is current.
// 2026-12-24 (iteration 336): ColourPart was the MeshSet (its owner is the scene object at 0x0c). Previous lines: commit f36ec135.
#include "mesh_set.h"

// 2026-12-18 (iteration 267): retired: the object is the DrawContext and +0x160 its `specials` array (Car::DrawCar reads the first
// light's SceneNode::world).

// The Stage object at Car+0x14fc: lighting range and the per-surface dust counts and scales.
// 2026-12-24 (iteration 343): RenderStage was the Stage (scene.shadowRange / shadowScale, splash, splashRate). Previous lines: commit 8124cf5a.

// One wheel of a Car as the shadow lights read it (Car+0x28, stride 0x330).
// 2026-12-24 (iteration 343): RenderWheel is retired (nothing uses it; it was a partial copy of the Wheel). Previous lines: commit 8124cf5a.

class Car;
// The Car as the render and shadow code sees it (0x469630-0x469a00).
// 2026-12-24 (iteration 343): CarRenderView is retired (nothing uses it; it was a partial copy of the Car). Previous lines: commit 8124cf5a.

// 2026-12-24 (iteration 343): PartSub is retired (nothing uses it; it was a partial copy of the Sprite). Previous lines: commit 8124cf5a.
// The Car as the surface mix and part clear read it (0x469e20, 0x469ea0).
// 2026-12-24 (iteration 343): MixWheel is retired (nothing uses it; it was a partial copy of the Wheel). Previous lines: commit 8124cf5a.
// 2026-12-24 (iteration 343): MixBody is retired (nothing uses it; it was a partial copy of the CarBody). Previous lines: commit 8124cf5a.
// 2026-12-24 (iteration 343): CarMixView is retired (nothing uses it; it was a partial copy of the Car). Previous lines: commit 8124cf5a.

// The texture ids the game object (DAT_0056b0c8) hands to DrawGauges.
// 2026-12-20 (iteration 278): retired: they are the Game's overlay Sprites (Game::indicators / gearFonts / meters, include/unk_4303e0.h),
// which Car::DrawGauges reads directly.

void RotateQuad(float* out, float base, float fraction, float a, float b, float c); // 0x46a790


// ---- particle emission / tyre tracks views (0x469a20, 0x46a000) ----
/* Car render and effect members (0x469630-0x46a89f). Map: analysis/range-4666a0.md section 5.
 * Views of the Car fields EmitEffects (0x469a20) and UpdateTyreTracks (0x46a000) touch; Car itself is
 * not restructured. Include after rallytrophy.h, race.h, car_particles.h and the emitter headers
 * wheel_spray.h, exhaust_smoke.h, car_tyre_smoke.h, car_debris.h, skid_marks.h, drivetrain.h. */

// 2026-12-20 (iteration 280): EmitBody is the CarBody (include/unk_41b9e0.h: position 0x14, local 0x20, vel 0x1cc, PointVel 0x4204f0, Forward();
// sprayLevel / sprayOrigin / sprayDir are bestWork / workPos / workNormal, the strongest friction contact of the step).

// The table object at Car+0x14fc: per surface id effect handles (1-based, 0 = none).
// 2026-12-24 (iteration 343): EmitSurfaceTable was the Stage (skidmark, effect1, effect2). Previous lines: commit 8124cf5a.

// 2026-12-20 (iteration 280): EmitWheel is the Wheel (include/unk_46c2c0.h: position 0x14, combinedSlip 0x294, active 0x298).

// The Car as the effect code sees it.
// 2026-12-24 (iteration 343): EmitCar is retired (nothing uses it; it was a partial copy of the Car). Previous lines: commit 8124cf5a.

#ifdef RT_LAYOUT_CHECKS
typedef char SZ_WheelSpray[sizeof(WheelSpray) == 0x12c ? 1 : -1];
typedef char SZ_CarEmitterB[sizeof(TyreSmoke) == 0x12c ? 1 : -1];
typedef char SZ_CarParticles[sizeof(CarParticles) == 0x130 ? 1 : -1];
typedef char SZ_CarEmitterC[sizeof(CarSparks) == 0x160 ? 1 : -1];
typedef char SZ_SkidMarks[sizeof(SkidMarks) == 0x6558 ? 1 : -1];
#endif

#endif
