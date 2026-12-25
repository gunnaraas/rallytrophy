// EffectBase: the stand-in for SceneNode (include/scene_object.h) that WindowRain (include/window_rain.h) and CityLight
// (include/city_light.h) still derive from; their own views of the SceneNode fields (0x04..0x123) are not yet rewritten over
// SceneNode's members (iteration 237 lead). Moved here from include/car_particles.h (2026-12-15, iteration 237).
// 2026-12-19 (iteration 276): CityLight derives from SceneNode now (include/unk_46eec0.h); WindowRain is the last user.
#ifndef EFFECT_BASE_H
#define EFFECT_BASE_H

class RenderDevice;
class Camera;

// Engine object base of the effects (vtable slots 0-9; ctor 0x4b2830, dtor
// 0x4b29c0, defined in another module). Holds no fields of its own here.
// 2026-12-24 (iteration 336): WindowRain, its last user, derives from SceneNode: EffectBase is retired. Previous lines: commit f36ec135.

#endif
