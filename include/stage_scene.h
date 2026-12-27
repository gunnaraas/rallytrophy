/* Stage scene helpers (map: analysis/range-409690.md, M5/M6): mesh effect scan, handle collection, object grid. */
// Formerly include/unk_40c830.h.
#ifndef STAGE_SCENE_H
#define STAGE_SCENE_H
#include <memory>
#include <string>
#include <vector>
#include "trail_queue.h"
#include "light.h"                  // SceneColor

// 2026-12-15 (iteration 220): SceneVec / SceneMesh / SceneMeshes / SceneHolder were the stand-ins for the Stage's object vectors and ModelObject / MeshNode (include/model_object.h,
// include/model_triangle_cache.h); Stage::sceneObjs / blockObjs use those now.

// 2026-12-15 (iteration 220): SceneHandleOwner / SceneHandleVec were the view of Stage::signs (SOwner40A7B0 in stage.h); unused.

// 2026-12-23 (iteration 323): SceneObj7c retired: StageScene::obj7c is a std::string. Previous lines: commit 1a3dffb7.

// 2026-12-24 (iteration 339): SceneDt, which nothing uses any more, is retired. Previous line: commit a1c0bcd1.

// 2026-12-15 (iteration 219, EH findings C): StageScene is the object at Stage + 0x1a0 (0x1a0 bytes) whose inlined destructor ends Stage::~Stage (states 42-52);
// its unwind map (tools/ehcheck.py; ehmap.py 0x40eb80 / 0x40ebc0) destroys empty-destructor members at 0x08, 0x0c, 0x18, 0x24, 0x30, 0x3c, 0x48, 0x50, 0x58, 0x68
// and the std::string at 0x7c. Their sizes follow from the gaps (4, 12 x 5, 8, 8, 16, 20 bytes); the loaders' views of the same bytes are StSceneState (stage.cpp).
// 2026-12-24 (iteration 344): SceneDt4 (no user) and SceneDt8 (it was Vec2: shadowRange, shadowScale) are gone. Previous lines: commit dcdc8784.
// 2026-12-24 (iteration 341): SceneDt12 was Vec3 (StageSceneOut, src/unk_40c790.cpp, had the last use). Previous line: commit 14e29c31.
// 2026-12-24 (iteration 340): the 16 and 20 bytes at 0x58 are two colours and an int (StageConfigLoader::particleColor, interiorWindowColor, lensFlare;
// include/unk_411600.h). Previous lines (SceneDt16, SceneDt20): commit a683ae03.
// 2026-12-25 (iteration 361): SceneColor is in include/light.h (was here a second time, without the subscript). Previous line: commit a957b479.
enum StageWeather { // the stage ini's WeatherEffect; InitEnvironment 0x4137c0 creates RainEffect for 1 and SnowFall for 2 (names ours)
    WEATHER_NONE,
    WEATHER_RAIN,
    WEATHER_SNOW
};
class StageScene {
public:
    ~StageScene() {}                       // inlined into Stage::~Stage; the out-of-line copy is 0x40eb80 (StageSceneOut, stage.cpp)
    float flareAlphaScale;                 // 0x00 (Stage + 0x1a0)
    int fogMode;                           // 0x04 (Stage + 0x1a4): copied to the draw context when DAT_00501434
    Color fogColor;                        // 0x08 (Stage + 0x1a8)
    Vec3 fog;                              // 0x0c (Stage + 0x1ac): fog range (near, far) and density
    Vec3 skidMarkColor;                    // 0x18 (Stage + 0x1b8)
    Vec3 ambientColor;                     // 0x24 (Stage + 0x1c4): the light colour of the shadow tables (BuildColourLuts 0x4701b0)
    Vec3 meshTint;                         // 0x30 (Stage + 0x1d0): ModelObject::TintVertices of the stage objects and track blocks
    Vec3 lightColor;                       // 0x3c (Stage + 0x1dc): copied to ShadowObject::color of the stage's sun light (Stage::Stage)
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
    float animalPropability;               // 0xa8 (Stage + 0x248): AnimalPropability (sic; chance per spawn, 1023 = always)
    int dynamics[20];                      // 0xac (Stage + 0x24c): Dynamics per surface (R0-R4, T0-T9, S0-S4)
    float elasticity[20];                  // 0xfc (Stage + 0x29c): Elasticity per surface (the contact bounce, CarBody::Respond)
    BYTE pad14c[0x19c - 0x14c];
};

// 2026-12-15 (iteration 219): the methods below were declared on StageScene, but their `this` is the whole Stage (the offsets are Stage offsets: 0x2c / 0x3c scene and block
// object vectors, 0x8c signs, 0x164.. grid origin, 0x19c cells; LoadEffect casts it to Stage). They keep this view of the Stage until the vectors have real element types.
// 2026-12-15 (iteration 220): StageView is retired; the five methods are Stage members (include/stage.h: ScanEffects, LoadEffect, CollectHandles, Cell, CellCoords) and
// vecA / vecB are Stage::sceneObjs / blockObjs (SceneNode* / ModelObject* elements), vecH is Stage::signs, the grid fields are Stage's own.
// 2026-12-15 (iteration 220): SceneStage was the view of a grid cell (StCell, src/unk_40c790.cpp) whose TimedLists lives at 0xc; Stage::CollectHandles takes the StCell.
#endif
