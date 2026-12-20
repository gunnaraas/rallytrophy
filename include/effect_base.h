// EffectBase: the stand-in for SceneNode (include/scene_object.h) that WindowRain (include/unk_4766d0.h) and CityLight
// (include/unk_46eec0.h) still derive from; their own views of the SceneNode fields (0x04..0x123) are not yet rewritten over
// SceneNode's members (iteration 237 lead). Moved here from include/unk_47c460.h (2026-12-15, iteration 237).
// 2026-12-19 (iteration 276): CityLight derives from SceneNode now (include/unk_46eec0.h); WindowRain is the last user.
#ifndef EFFECT_BASE_H
#define EFFECT_BASE_H

class RenderDevice;
class Camera;

// Engine object base of the effects (vtable slots 0-9; ctor 0x4b2830, dtor
// 0x4b29c0, defined in another module). Holds no fields of its own here.
class EffectBase {
public:
    EffectBase();                      // 0x4b2830
    virtual ~EffectBase();             // 0x4b29c0
    virtual void vf1();                // 0x4b2c10
    virtual void vf2();                // 0x48e660
    virtual void vf3();                // 0x4b2d50
    virtual void vf4();                // 0x4b2fc0
    virtual void Render(RenderDevice* device, Camera* camera); // slot 5: 0x4b3000
    virtual void vf6(RenderDevice* device, Camera* camera, int unused); // 0x4031e0 (0x477080 in WindowRain)
    virtual void SetFlag04(int on);    // 0x4b3010
    virtual int vf8();                 // 0x4890c0: return 1
    virtual void Clear();              // slot 9: 0x4790e0 in Effect
};

#endif
