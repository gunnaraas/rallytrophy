/* Car::UpdateLights (0x45de90): the light records of the car and the damage they take. Map:
 * analysis/range-459890.md section 4. Include after race.h; Car only gets the method declaration.
 * The fields are read through the raw views below (offsets from CarObject in car.h). */
// Formerly include/unk_45de90.h.
#ifndef CAR_UPDATE_LIGHTS_H
#define CAR_UPDATE_LIGHTS_H

// 2026-12-15 (iteration 215): CarLight derives from SceneNode now (include/unk_46e880.h), so UpdateLights reads Car::LightRec (CarLight* light,
// broken, mesh, target, on) and Car::glow (ModelObject*) and calls SceneNode::Detach 0x4b2b90 (this view's Show).

// 2026-12-15 (iteration 214): body / gear / brake / noFrontLight / broken / lightPos of the view are Car members now (CarBody::pos / rot / box / boxB,
// Drivetrain::gear, Car::brake / noFrontLight / lightBreaks / lightPos).

// 2026-12-15 (iteration 215): the light records and glows are Car members (see above); the view keeps only the sprite pointer at 0x1be90
// (Car::sprite1be90 is a Sprite*; UpdateLights writes Car::lightsLit / lightsBraking into its first dword, an int vs the Sprite's Texture*,
// not retyped).

// The Car as UpdateLights sees it: the sprite pointer at 0x1be90, written through its first dword.
// 2026-12-24 (iteration 343): LightsCar is retired (nothing uses it; it was a partial copy of the Car). Previous lines: commit 8124cf5a.

// 2026-12-15 (iteration 211): LightsCar stays. LightRec (unk_45e480.h) has `CarLight* light`, `BYTE flag`, `int mesh`, `int unkc` where
// LightsRec reads LightSprite*, dead, float* target (the mesh value above 0.3) and int* out; Car+0x1c738 (noFrontLight) is padding
// (unk1c738[4]) and the glows at 0x1be9c..0x1bebc are ModelObject* glow[8] elements, not LightSprite*.
// 2026-12-15 (iteration 213): LightRec is now `CarLight* light, BYTE broken, float* mesh, Texture** target, Texture* off, int unk14, Texture* on`
// (`mesh` at +0x08 is MeshModel::Find(position) = the float this view calls target; `target` at +0x0c is the view's `out`; `on` at +0x18 its
// `value`). The view stays because Show 0x4b2b90 (SceneNode::Detach) and the flags byte at +0x0c are SceneNode members and CarLight derives from
// EffectBase here (a CarLight : SceneNode change moves CullSphere bounds / position[] / unk8, i.e. the exact CarLight TU unk_46e880.cpp).
// 2026-12-15 (iteration 215): CarLight : SceneNode landed (CarLight::Render exact through SceneTransform::translation()); the records, glows and
// flags are Car / SceneNode members now and only the sprite pointer view is left (see above).
#endif
