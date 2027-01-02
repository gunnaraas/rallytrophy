// StageScene, the scene settings of a stage, mostly from the stage ini.
#ifndef STAGE_SCENE_H
#define STAGE_SCENE_H
#include <memory>
#include <string>
#include <vector>
#include "pace_note_queue.h"
#include "sprite.h"                 // ColorF

// StageScene is the object at Stage + 0x1a0 (0x1ec bytes). Its out-of-line destructor (0x40eb80) destroys no array of
// Vec2, so it ends before Stage::forceRange.

// The stage ini's WeatherEffect; Stage::InitEnvironment (0x4137c0) creates RainEffect for 1 and SnowFall for 2.
enum StageWeather {
    WEATHER_NONE,
    WEATHER_RAIN,
    WEATHER_SNOW
};
class StageScene {
public:
    ~StageScene() {}                       // 0x40eb80 is the out-of-line copy; Stage::~Stage inlines this
    float flareAlphaScale;                 // 0x00 (Stage + 0x1a0)
    int fogMode;                           // 0x04 (Stage + 0x1a4): copied to the draw context when g_detail.fog
    Color fogColor;                        // 0x08 (Stage + 0x1a8)
    Vec3 fog;                              // 0x0c (Stage + 0x1ac): fog range (near, far) and density
    Vec3 skidMarkColor;                    // 0x18 (Stage + 0x1b8)
    Vec3 ambientColor;                     // 0x24 (Stage + 0x1c4): light color of the shadow tables (BuildColourLuts 0x4701b0)
    Vec3 meshTint;                         // 0x30 (Stage + 0x1d0): tint of the stage objects and track blocks
    Vec3 lightColor;                       // 0x3c (Stage + 0x1dc): color of the stage's sun light
    Vec2 shadowRange;                  // 0x48 (Stage + 0x1e8): ShadowRange
    Vec2 shadowScale;                  // 0x50 (Stage + 0x1f0): ShadowScale
    ColorF particleColor;              // 0x58 (Stage + 0x1f8): ParticleColor (the dust of the cars)
    ColorF interiorWindowColor;        // 0x68 (Stage + 0x208): InteriorWindowColor (the cars' windows)
    int lensFlare;                         // 0x78 (Stage + 0x218): LensFlare
    std::string lensFlareSettings;         // 0x7c (Stage + 0x21c): LensFlareSettings, a file of data/global/flares/
    int weatherEffect;                     // 0x8c (Stage + 0x22c): WeatherEffect (0 none, rain / snow)
    float driveLightIntensity;             // 0x90 (Stage + 0x230): DriveLightIntensity
    float animalSpeed[2];                  // 0x94 (Stage + 0x234): AnimalSpeed ([0] walking, [1] scared)
    // AnimalAnimationSpeed: animation phase per unit walked, over animalSpeed[0].
    float animalAnimationSpeed;            // 0x9c (Stage + 0x23c)
    // AnimalActivateDistance: spawn on a record within this distance of the player, and farther than the activate
    // distance minus the scare distance.
    float animalActivateDistance;          // 0xa0 (Stage + 0x240)
    float animalScareDistance;             // 0xa4 (Stage + 0x244): AnimalScareDistance
    // AnimalPropability (sic): chance, 0 to 1, that the animal runs when a car comes near a path; a path is tried once
    // until ResetAnimal.
    float animalPropability;               // 0xa8 (Stage + 0x248)
    int dynamics[20];                      // 0xac (Stage + 0x24c): Dynamics per surface (R0-R4, T0-T9, S0-S4)
    float elasticity[20];                  // 0xfc (Stage + 0x29c): Elasticity per surface (contact bounce)
    BYTE pad14c[0x19c - 0x14c];            // 0x14c: room for 20 floats; maybe Damage, which the ini has and nothing reads
    int reset[20];                         // 0x19c (Stage + 0x33c): Reset per surface: stuck on it; > 1: also g_resetTimeIllegal2
};

#endif
