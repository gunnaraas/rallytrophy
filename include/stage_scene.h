/* Stage scene helpers (map: analysis/range-409690.md, M5/M6): mesh effect scan, handle collection, object grid. */
#ifndef STAGE_SCENE_H
#define STAGE_SCENE_H
#include <memory>
#include <string>
#include <vector>
#include "pace_note_queue.h"
#include "light.h"                  // SceneColor

// StageScene is the object at Stage + 0x1a0 (0x19c bytes). Its inlined destructor ends Stage::~Stage (states 42-52):
// the unwind map destroys empty-destructor members at 0x08, 0x0c, 0x18, 0x24, 0x30, 0x3c, 0x48, 0x50, 0x58, 0x68
// and the std::string at 0x7c.
enum StageWeather { // the stage ini's WeatherEffect; InitEnvironment 0x4137c0 creates RainEffect for 1 and SnowFall for 2 (names ours)
    WEATHER_NONE,
    WEATHER_RAIN,
    WEATHER_SNOW
};
class StageScene {
public:
    ~StageScene() {}                       // inlined into Stage::~Stage; the out-of-line copy is 0x40eb80
    float flareAlphaScale;                 // 0x00 (Stage + 0x1a0)
    int fogMode;                           // 0x04 (Stage + 0x1a4): copied to the draw context when g_detail.fog
    Color fogColor;                        // 0x08 (Stage + 0x1a8)
    Vec3 fog;                              // 0x0c (Stage + 0x1ac): fog range (near, far) and density
    Vec3 skidMarkColor;                    // 0x18 (Stage + 0x1b8)
    Vec3 ambientColor;                     // 0x24 (Stage + 0x1c4): the light colour of the shadow tables (BuildColourLuts 0x4701b0)
    Vec3 meshTint;                         // 0x30 (Stage + 0x1d0): ModelObject::TintVertices of the stage objects and track blocks
    Vec3 lightColor;                       // 0x3c (Stage + 0x1dc): copied to Light::color of the stage's sun light (Stage::Stage)
    Vec2 shadowRange;                  // 0x48 (Stage + 0x1e8): ShadowRange
    Vec2 shadowScale;                  // 0x50 (Stage + 0x1f0): ShadowScale
    SceneColor particleColor;               // 0x58 (Stage + 0x1f8): ParticleColor (the dust of the cars)
    SceneColor interiorWindowColor;         // 0x68 (Stage + 0x208): InteriorWindowColor (factorColor of the cars' "windows" sprite)
    int lensFlare;                         // 0x78 (Stage + 0x218): LensFlare
    std::string lensFlareSettings;         // 0x7c (Stage + 0x21c): LensFlareSettings, a file of data/global/flares/
    int weatherEffect;                     // 0x8c (Stage + 0x22c): WeatherEffect (0 none, rain / snow)
    float driveLightIntensity;             // 0x90 (Stage + 0x230): DriveLightIntensity
    float animalSpeed[2];                  // 0x94 (Stage + 0x234): AnimalSpeed ([0] walking, [1] inside the scare distance)
    float animalAnimationSpeed;            // 0x9c (Stage + 0x23c): AnimalAnimationSpeed (animation phase per unit walked, over animalSpeed[0])
    float animalActivateDistance;          // 0xa0 (Stage + 0x240): AnimalActivateDistance (spawn on a record within this distance of the player ...)
    float animalScareDistance;             // 0xa4 (Stage + 0x244): AnimalScareDistance (... and outside activate - scare)
    float animalPropability;               // 0xa8 (Stage + 0x248): AnimalPropability (sic): chance, 0..1, that the animal runs when a car comes near a path; a path is tried once until ResetAnimal
    int dynamics[20];                      // 0xac (Stage + 0x24c): Dynamics per surface (R0-R4, T0-T9, S0-S4)
    float elasticity[20];                  // 0xfc (Stage + 0x29c): Elasticity per surface (the contact bounce, CarBody::Respond)
    BYTE pad14c[0x19c - 0x14c];
};

#endif
