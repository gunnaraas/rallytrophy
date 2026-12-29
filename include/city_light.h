/* CityLight (0x46eec0-0x46fa7f): the street-lamp glow and lens flare of the city stages, one per
 * lamp object of the Stage (0x16c bytes, vtable 0x4e1f88). Map: analysis/range-46d830.md section 6.
 * Include after rallytrophy.h, race.h, car_particles.h, car_debris.h and snow_fall.h. */
#ifndef CITY_LIGHT_H
#define CITY_LIGHT_H
#include "scene_object.h"
#include "car_light.h"

class CityLight : public SceneNode {
public:
    CityLight(SceneNode* source, TextureCacheState* loader, Sprite* glowSprite, Sprite* flareSprite); // 0x46eec0
    ~CityLight();                      // 0x46f300 (scalar deleting dtor 0x46f2e0)
    virtual void Render(RenderDevice* device, Camera* camera); // 0x46f360 (slot 5, SceneNode::Render)
    virtual void Draw(RenderDevice* device, Camera* camera, class DrawQueue* queue) { Render(device, camera); } // slot 6 (0x477080, folded)

    const Vec3& Forward() const { return world.Row(2); }   // 0x80: facing of the lamp (the quad normal and the flare direction)
    const Vec3& Position() const { return world.translation(); }        // 0x90: world position of the lamp

    Sprite* glow;                      // 0x124: the glow material (Stage+0x6b4), shared by all lamps
    Sprite* flare;                     // 0x128: the flare material (Stage+0x788)
    float exponent;                    // 0x12c: power on the facing for the flare brightness
    float size;                        // 0x130: half size of the glow and offset of the depth
    float scale;                       // 0x134
    float bias;                        // 0x138
    Vec3 corner[4];                    // 0x13c: offsets of the four flare quad corners
};

#endif
