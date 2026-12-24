/* Stage scene helpers (map: analysis/range-409690.md, M5/M6): mesh effect scan, handle collection, object grid. */
#ifndef UNK_40C830_H
#define UNK_40C830_H
#include <memory>
#include <string>
#include <vector>
#include "unk_40b560.h"

// 2026-12-15 (iteration 220): SceneVec / SceneMesh / SceneMeshes / SceneHolder were the stand-ins for the Stage's object vectors and ModelObject / MeshNode (include/model_object.h,
// include/model_triangle_cache.h); Stage::sceneObjs / blockObjs use those now. Old text:
#if 0
template <class T> struct SceneVec {      // std::vector<T*> layout without the destructor
    std::allocator<T*> allocator;
    T** first;
    T** last;
    T** end;
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
    T*& operator[](unsigned int i) { return first[i]; }
};

struct SceneMesh {                         // vector<int*> of effect objects at 0x30
    BYTE pad[0x30];
    std::vector<int*> fx;
};

struct SceneMeshes { SceneMesh* At(int index); };   // 0x4a6800

struct SceneHolder {                       // a scene object with a mesh container at 0x124 (At = 0x4a6800)
    BYTE pad0[4];
    int type;                              // 0x04
    BYTE pad1[0x124 - 8];
    SceneMeshes meshes;                    // 0x124
};
#endif

// 2026-12-15 (iteration 220): SceneHandleOwner / SceneHandleVec were the view of Stage::signs (SOwner40A7B0 in stage.h); unused. Old text:
#if 0
struct SceneStage;
struct SceneHandleOwner {
    BYTE pad[0x50];
    int handle;                            // 0x50
};
struct SceneHandleVec {                    // first/last of a pointer vector whose allocator byte lies elsewhere
    SceneHandleOwner** first;
    SceneHandleOwner** last;
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
    SceneHandleOwner*& operator[](unsigned int i) { return first[i]; }
};
#endif

// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-23 (iteration 323): SceneObj7c retired: StageScene::obj7c is a std::string. Previous lines: commit 1a3dffb7.

// 2026-12-24 (iteration 339): SceneDt, which nothing uses any more, is retired. Previous line: commit a1c0bcd1.

#if 0 // 2026-12-15 (iteration 219): split into StageScene (the member object) and StageView (the Stage methods), see below
class StageScene {
public:
    ~StageScene() {}                       // inlined into Stage::~Stage; the out-of-line copy is 0x40eb80 (unk_40c830.cpp)
    void ScanEffects();                    // 0x410380
    void LoadEffect(int* p);               // 0x410720
    void CollectHandles(SceneStage* s, GrowArray* out); // 0x410f70
    int CellIndex(float* pos);             // 0x411080
    void CellCoords(float* pos, int* x, int* z); // 0x4110c0
    BYTE pad0[0x28 - 10];
    SceneDt dt0, dt1, dt2, dt3, dt4, dt5, dt6, dt7, dt8, dt9;   // 0x1e..0x27
    SceneVec<SceneHolder> vecA;            // 0x28
    SceneVec<SceneHolder> vecB;            // 0x38
    BYTE pad48[0x7c - 0x48];
    SceneObj7c obj7c;                      // 0x7c (16 bytes)
    SceneHandleVec vecH;                   // 0x8c: handle-owner pointers (no allocator byte fits before them)
    BYTE pad94[0x164 - 0x94];
    float originX;                         // 0x164
    BYTE pad168[4];
    float originZ;                         // 0x16c
    BYTE pad170[0x188 - 0x170];
    float cellW;                           // 0x188
    BYTE pad18c[4];
    float cellH;                           // 0x190
    int cols;                              // 0x194
    int rows;                              // 0x198
    BYTE* cells;                           // 0x19c: 0xb0-byte cells
};
#endif
// 2026-12-15 (iteration 219, EH findings C): StageScene is the object at Stage + 0x1a0 (0x1a0 bytes) whose inlined destructor ends Stage::~Stage (states 42-52);
// its unwind map (tools/ehcheck.py; ehmap.py 0x40eb80 / 0x40ebc0) destroys empty-destructor members at 0x08, 0x0c, 0x18, 0x24, 0x30, 0x3c, 0x48, 0x50, 0x58, 0x68
// and the std::string at 0x7c. Their sizes follow from the gaps (4, 12 x 5, 8, 8, 16, 20 bytes); the loaders' views of the same bytes are StSceneState (unk_40c790.cpp).
#if 0 // 2026-12-16 (iteration 247): the 4-byte member at 0x08 is the fog colour (StageConfigLoader::fogB/G/R/A, include/unk_411600.h), copied as a word to the draw context
struct SceneDt4 { float v; ~SceneDt4() {} };
#endif
struct SceneDt4 { int v; ~SceneDt4() {} };   // 2026-12-16 (iteration 247): v = the packed fog colour bytes (B, G, R, 0)
// 2026-12-24 (iteration 341): SceneDt12 was Vec3 (StageSceneOut, src/unk_40c790.cpp, had the last use). Previous line: commit 14e29c31.
struct SceneDt8 { float x, y; ~SceneDt8() {} };
// 2026-12-24 (iteration 340): the 16 and 20 bytes at 0x58 are two colours and an int (StageConfigLoader::particleColor, interiorWindowColor, lensFlare;
// include/unk_411600.h). Previous lines (SceneDt16, SceneDt20): commit a683ae03.
struct SceneColor { float v[4]; ~SceneColor() {} }; // r, g, b, a
enum StageWeather { // the stage ini's WeatherEffect; InitEnvironment 0x4137c0 creates RainEffect for 1 and SnowFall for 2 (names ours)
    WEATHER_NONE,
    WEATHER_RAIN,
    WEATHER_SNOW
};
class StageScene {
public:
    ~StageScene() {}                       // inlined into Stage::~Stage; the out-of-line copy is 0x40eb80 (StageSceneOut, unk_40c790.cpp)
    // 2026-12-24 (iteration 340): inline getters, inferred from the inline budget of Stage::InitEnvironment 0x4137c0: the original spends two call sites (one before
    // the strings, one at the particle colour) that plain member reads do not have; without them the destructor of the "CarBodyEnv" temporary is expanded,
    // in the original it is a call. The third, GetWeatherEffect, is a guess that gives the body size both builds need. The names are ours.
    int HasLensFlare() const { return lensFlare; }
    int GetWeatherEffect() const { return weatherEffect; }
    const SceneColor& GetParticleColor() const { return particleColor; }
#if 0 // 2026-12-16 (iteration 247): named after StageConfigLoader's ini keys (include/unk_411600.h: Stage + 0x1a0..0x1d0); RaceSession::FUN_00493650 copies them to the draw context
    BYTE pad0[8];
    SceneDt4 m08;                          // 0x08
    SceneDt12 m0c, m18, m24, m30, m3c;     // 0x0c .. 0x44
#endif
    float flareAlphaScale;                 // 0x00 (Stage + 0x1a0)
    int fogMode;                           // 0x04 (Stage + 0x1a4): copied to the draw context when DAT_00501434
    Color fogColor;                        // 0x08 (Stage + 0x1a8)
    Vec3 fog;                              // 0x0c (Stage + 0x1ac): fog range (near, far) and density
    Vec3 skidMarkColor;                    // 0x18 (Stage + 0x1b8)
    Vec3 ambientColor;                     // 0x24 (Stage + 0x1c4): the light colour of the shadow tables (BuildColourLuts 0x4701b0)
    Vec3 meshTint;                         // 0x30 (Stage + 0x1d0): ModelObject::TintVertices of the stage objects and track blocks
    Vec3 lightColor;                       // 0x3c (Stage + 0x1dc): copied to ShadowObject::color of the stage's sun light (Stage::Stage)
    SceneDt8 shadowRange;                  // 0x48 (Stage + 0x1e8): ShadowRange
    SceneDt8 shadowScale;                  // 0x50 (Stage + 0x1f0): ShadowScale
    SceneColor particleColor;               // 0x58 (Stage + 0x1f8): ParticleColor (the dust of the cars)
    SceneColor interiorWindowColor;         // 0x68 (Stage + 0x208): InteriorWindowColor (factorColor of the cars' "windows" sprite)
    int lensFlare;                         // 0x78 (Stage + 0x218): LensFlare
    std::string lensFlareSettings;         // 0x7c (Stage + 0x21c): LensFlareSettings, a file of data/global/flares/
#if 0 // 2026-12-19 (iteration 272): the stage ini's Animal* values (StageConfigLoader::animalSpeed .. animalPropability, include/unk_411600.h:
      // Stage + 0x234..0x248), read by Stage::UpdateAnimal 0x417540. Old line:
    BYTE pad8c[0x1a0 - 0x8c];
#endif
#if 0 // 2026-12-19 (iteration 277): the stage ini's WeatherEffect / DriveLightIntensity (StageConfigLoader::weatherEffect / driveLightIntensity,
      // include/unk_411600.h: Stage + 0x22c / 0x230). fakematch: typed with the surface tables below for the LoadConfig 0x411600 symbol-count
      // tie (NOTES iteration 277). Old line:
    BYTE pad8c[0x94 - 0x8c];
#endif
    int weatherEffect;                     // 0x8c (Stage + 0x22c): WeatherEffect (0 none, rain / snow)
    float driveLightIntensity;             // 0x90 (Stage + 0x230): DriveLightIntensity
    float animalSpeed[2];                  // 0x94 (Stage + 0x234): AnimalSpeed ([0] walking, [1] inside the scare distance)
    float animalAnimationSpeed;            // 0x9c (Stage + 0x23c): AnimalAnimationSpeed (animation phase per unit walked, over animalSpeed[0])
    float animalActivateDistance;          // 0xa0 (Stage + 0x240): AnimalActivateDistance (spawn on a record within this distance of the player ...)
    float animalScareDistance;             // 0xa4 (Stage + 0x244): AnimalScareDistance (... and outside activate - scare)
    float animalPropability;               // 0xa8 (Stage + 0x248): AnimalPropability (sic; chance per spawn, 1023 = always)
#if 0 // 2026-12-19 (iteration 277): the stage ini's per-surface Dynamics / Elasticity values (StageConfigLoader::dynamics / elasticity,
      // include/unk_411600.h: Stage + 0x24c / 0x29c; CarBody::Respond 0x41ef60 scales the normal impulse by elasticity[tri->id]). Old line:
    BYTE padac[0x1a0 - 0xac];
#endif
    int dynamics[20];                      // 0xac (Stage + 0x24c): Dynamics per surface (R0-R4, T0-T9, S0-S4)
    float elasticity[20];                  // 0xfc (Stage + 0x29c): Elasticity per surface (the contact bounce, CarBody::Respond)
    BYTE pad14c[0x19c - 0x14c];
};

// 2026-12-15 (iteration 219): the methods below were declared on StageScene, but their `this` is the whole Stage (the offsets are Stage offsets: 0x2c / 0x3c scene and block
// object vectors, 0x8c signs, 0x164.. grid origin, 0x19c cells; LoadEffect casts it to Stage). They keep this view of the Stage until the vectors have real element types.
// 2026-12-15 (iteration 220): StageView is retired; the five methods are Stage members (include/stage.h: ScanEffects, LoadEffect, CollectHandles, Cell, CellCoords) and
// vecA / vecB are Stage::sceneObjs / blockObjs (SceneNode* / ModelObject* elements), vecH is Stage::signs, the grid fields are Stage's own. The old class follows, disabled.
#if 0
class StageView {
public:
    void ScanEffects();                    // 0x410380
    void LoadEffect(int* p);               // 0x410720
    void CollectHandles(SceneStage* s, GrowArray* out); // 0x410f70
    int CellIndex(float* pos);             // 0x411080
    void CellCoords(float* pos, int* x, int* z); // 0x4110c0
    BYTE pad0[0x28];
    SceneVec<SceneHolder> vecA;            // 0x28
    SceneVec<SceneHolder> vecB;            // 0x38
    BYTE pad48[0x8c - 0x48];
    SceneHandleVec vecH;                   // 0x8c: handle-owner pointers (no allocator byte fits before them)
    BYTE pad94[0x164 - 0x94];
    float originX;                         // 0x164
    BYTE pad168[4];
    float originZ;                         // 0x16c
    BYTE pad170[0x188 - 0x170];
    float cellW;                           // 0x188
    BYTE pad18c[4];
    float cellH;                           // 0x190
    int cols;                              // 0x194
    int rows;                              // 0x198
    BYTE* cells;                           // 0x19c: 0xb0-byte cells
};
#endif
// 2026-12-15 (iteration 220): SceneStage was the view of a grid cell (StCell, src/unk_40c790.cpp) whose TimedLists lives at 0xc; Stage::CollectHandles takes the StCell. Old text:
#if 0
struct SceneStage {                        // object whose TimedLists lives at 0xc
    BYTE pad[0xc];
    TimedLists lists;
};
#endif
#endif
