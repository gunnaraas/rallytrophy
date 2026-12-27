/* Rear-view mirror (0x464ab0-0x4653ef, stub 0x4653c0; SkidFrustum ctor/dtor 0x4653f0/0x465460).
 * Map: analysis/range-4649f0.md section 1. Include after race.h and rallytrophy.h (and
 * car_render.h / skid_marks.h for CanSee and the frustum static).
 */
// Formerly include/unk_464ab0.h.
#ifndef CAR_MIRROR_H
#define CAR_MIRROR_H


// 2026-12-15 (iteration 218): MirrorBody is the CarBody (include/unk_41b9e0.h): axisX / axisY / axisZ = local rows 0 / 1 / 2 (0x20 / 0x30 / 0x40), m0 / m1 / m2 = world
// rows (0x60 / 0x70 / 0x80), unka4 = world.m[17], eyeBlendY / frontZ = boundsA.b.y / .z (0xb0 / 0xb4), centre = boundsA.c (0xb8).
// 2026-12-24 (iteration 341): MirrorStage and MirrorCar were the Stage (its scene) and the Car. Previous lines: commit 14e29c31.

// MirrorView (the view helper static at 0x509080, 0x1cc bytes) moved to include/race.h: ViewManager derives from it.

// The draw context static at 0x509250 (DrawContext, 0x194 bytes) as the mirror fills it, plus the
// method 0x4b8310 that DrawContext does not declare.
// 2026-12-20 (iteration 282): DrawContext declares 0x4b8310 (Slot1, the view broadcast to its roots); the method is retired here.
// 2026-12-24 (iteration 341): MirrorContext was the DrawContext (include/draw_context.h). Previous lines: commit 14e29c31.

// 2026-12-20 (iteration 283): the frustum static at 0x508f68 is ViewFrustum (include/view_frustum.h); MirrorFrustum was its view.

// 2026-12-20 (iteration 282): MirrorObject is the SceneNode (flags, world, boundsA); Car::CanSee reads the CarBody.

// 2026-12-24 (iteration 341): MirrorDevice was the RenderDevice (include/rallytrophy.h). Previous lines: commit 14e29c31.

// 2026-12-15 (iteration 211): MirrorCar stays. CarBody::boxC (0xb8) and box/boxB are IV (plain floats) and rot/world are Mat4/PlainMat4 where
// MirrorBody reads Vec3 at 0xb8, 0x40 and 0x80 (`Vec3 eye = body->centre`, `-body->axisZ` is the out-of-line Vec3::operator-() 0x4203b0);
// a CarBody spelling needs those members as Vec3 or a copy. MirrorCar::CanSee (0x464ea0) is a method with no Car data access that Car
// does not declare (car_render.h calls it as CarRenderView::CanSee).
// 2026-12-15 (iteration 218): MirrorBody is retired (the CarBody, see above). MirrorCar itself stays for CanSee 0x464ea0, which a plain Car does not declare.
#endif
