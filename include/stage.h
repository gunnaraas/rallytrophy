// Full layout of Stage (0x2534 bytes; ctor 0x40c9b0, dtor 0x40ebc0). The destructible members and their order come
// from the unwind maps of both functions (states 0-41 = members in declaration order); the member types are chosen so
// that VC6 generates the same destruction code as the original: see ~Stage. Include this header first in
// the Stage TUs; it hides the partial declaration in race.h.
#ifndef STAGE_H
#define STAGE_H
#define STAGE_FULL_LAYOUT
#include <memory>
#include <string>
#include <string.h>
#include <stddef.h>
#include <vector>
#include "race.h"
#include "rallytrophy.h"
#include "stage_caches.h"
#include "stage_cell.h"
#include "stage_scene.h"
#include "model_object.h"
#include "animal_path.h"
#include "mesh_set_loader.h"

// Owned objects (only their destructors matter here).
class SceneNode; class Sky; class WeatherEffect; class AiPath; class StageCell;
struct PaceNote; class File;
#include "tri_collector.h"           // TriCollector (Stage::CollectNearSphere / CollectInSphere)
#include "sprite_list.h"
#include "stage_sign.h"
// One ambient sound event of the stage (0x88 bytes, dtor 0x40f380): a SoundSource plus its sample and random timing.
struct AmbientSound : public SoundSource {
    Sample* eventSample;               // 0x70: loaded by Stage::LoadSounds, released by ~Stage
    int timer;                         // 0x74: ms until it is played again
    float minTime, maxTime;            // 0x78, 0x7c: s
    float minVol, maxVol;              // 0x80, 0x84
};
struct PlaceObj;
#include "pace_note.h"

// Empty-destructor value members (unwind through 0x402c90; arrays through the EH vector iterators with 0x490ad0).

// One 0x48-byte placed record: a segment from start to end, its frame and radius (empty ctor / dtor: the Stage's EH states).
struct SplitGate {
    SplitGate() {}
    ~SplitGate() {}
    Vec3 start;                        // 0x00: a point of the gate plane
    Vec3 end;                          // 0x0c
    Vec3 pos;                          // 0x18: centre of the gate
    Vec3 side;                         // 0x24: normal of the gate plane
    Vec3 dir;                          // 0x30: unit vector along the gate
    float length;                      // 0x3c: length of the gate
    float radius, radiusSquared;       // 0x40, 0x44: radius and its square
};
#include "stage_base.h"

// The game's intrusive list (0x14 bytes). A node with a user destructor is deleted through its scalar deleting
// destructor (0x49ada0, list at 0x98); plain nodes go to operator delete (lists at 0xac, 0xc0).

class Stage {
public:
    ResetPoint* GetResetPoint(int index);
    Sprite* WeatherMaterial();              // 0x414360: of the rain or snow, 0 without weather
    Stage(int a, int b, int c, int d);  // 0x40c9b0
    ~Stage();                          // 0x40ebc0
    void ReloadModels(int a);
    void ResetSignsAndAnimal();
    void SetRace(class RaceMode* race);
    void LoadSaveBlock(void* data);     // 0x416ec0
    void SetReplayMode(int mode);       // 0x416ef0
    int GetReplayMode() const { return replayMode; }
    // Name ours: Car::SetState, Car::PlaceAt and Car::UpdateWheelContact all copy the value through the FPU, as an accessor's value is.
    float Roughness(int surface) const { return roughness[surface]; }
    void UpdateAnimal(class Player* player, int time, int dt); // 0x417540: the roaming animal (spawn near the player, walk its path record)
    ResetPoint* NearestResetPoint(Vec3* position, int flag); // nearest reset point
    void StepSigns(int dt);
    void UpdateAmbient(int dt);         // 0x4160c0: counts the ambient sounds' timers down by dt ms and plays them
    void PlayAll();               // 0x416010: starts the ambient track and the positional sounds
    void StopAll();               // 0x416050: stops them
    void CollectVisible(class Camera* view, class DrawContext* context); // 0x411170
    void RenderSky(class RenderDevice* device, class Camera* view); // 0x411350
    void UpdateWeather(class RenderDevice* device, class Camera* view, class DrawContext* context, float dt); // 0x411460
    void UpdateSky(class RenderDevice* device, class Camera* view, class DrawContext* context, float dt); // 0x411490
    // Stage::Stage 0x40c9b0 calls ScanEffects at 0x40e6a2 and the cell lookup; CollectVisible 0x411170 calls Cell, then CollectRoots
    // with the cell.
    void Build();                          // 0x40fcc0: the scene objects, reset points and pace notes into the grid cells
    void FillCells();                      // 0x40f390: each cell's list of the objects near it
    void ScanEffects();                    // 0x410380: LoadEffect for every mesh effect of the block and type-1 scene objects
    void LoadEffect(MeshChunk* mesh);               // 0x410720: river / waterfall / water effect of one mesh chunk
    void CollectRoots(StageCell* cell, class DrawContext* out); // 0x410f70: the cell's lists of blocks and objects, then the handles of the signs
    StageCell* Cell(float* pos);              // 0x411080: the grid cell holding pos
    void CellCoords(float* pos, int* x, int* z); // 0x4110c0: grid column / row of pos, clamped
    SampleHolder* GetAccelerationSound(int i); // 0x416240: surface sound slot i (0..15) or null
    PaceNote* FindPaceNote(float* p);       // 0x416980: the pace note nearest to p in its cell (XZ distance < 1000)
    void Save(File* f);                    // 0x416e70: version, saveHead and saveBlock
    void LoadAnimal();                     // 0x416f30: stage<N>.apf path records and the roaming animal
    void ResetAnimal();                    // 0x417430
    int AnimalWithin(const float* p, float r); // 0x417e60: 1 = the roaming animal is within r of p
    void CollectNearSphere(TriCollector* out, SceneSphere* sphere); // 0x4114c0: collision meshes of the sphere's cell whose own sphere touches it
    void CollectInSphere(TriCollector* out, SceneSphere* sph);   // 0x411520: collision meshes of the cell whose sphere touches sph (XZ)
    void AddPoint();                       // 0x4149d0: appends a track point when the recorded body moved > 10 units
    Camera* FindCameraZone(const float* p); // 0x414870: the camera zone whose view cone holds p
    void LoadConfig(const char* path);     // 0x411600: the stage ini, then the CPU split times
    void LoadReset();                      // 0x414b20: data/reset<N>.bin into the reset points
    void LoadSoundFiles();                 // 0x416260: stage<N>.npf speech records and stage<N>.spf positional sounds
    void LoadSounds();                     // 0x415370: ambient / event sounds and the surface sound sets
    void InitEnvironment(const std::string& dir); // 0x4137c0: flares / sky, weather effect, skid sprite, car environment map
    void AddStart(PlaceObj* o);            // 0x414fe0: a "start" object's position into starts[digit]
    void AddSplit(PlaceObj* o);            // 0x4150b0: a "split" object's gate into splits[number]
    SampleHolder* GetRollSound(int i);     // 0x4161c0: rollSounds[i] (i in 0..15) or null
    SampleHolder* GetGroundSound(int i);   // 0x4161e0: groundSounds[i]
    SampleHolder* GetSlideSound(int i);    // 0x416200: slideSounds[i]
    SampleHolder* GetBrakeSound(int i);    // 0x416220: brakeSounds[i]

    int trackNumber;                               // 0x000: track number
    int stageNumber;                        // 0x004: stage number
    std::string name;                          // 0x008: track directory (std::string layout)
    SceneNode* skyObject;                   // 0x018
    Vec3 sunPosition;                       // 0x01c: position of the "sun" object of the sky model (stage<N>sky.bmf); Sky::direction gets a copy
    std::vector<SceneNode*> sceneObjs;          // 0x028: scene objects (model parts of type 1, lights, ...); ScanEffects reads the type-1 ones as ModelObject
    std::vector<ModelObject*> blockObjs;        // 0x038: the track block models (ModelFile::blocks of the stage model); Stage::Stage sets them baked and rebuilds their triangle caches
    std::vector<SceneNode*> colObjects;         // 0x048
    std::vector<ModelObject*> colBlocks;            // 0x058
    std::vector<SceneNode*> preloadObjs;                  // 0x068
    std::vector<Camera*> cameraZones;              // 0x078: the type-3 (camera) parts of model 1 (Stage::Stage), scanned by FindCameraZone
    std::vector<StageSign*> signs;            // 0x088: the signs and checkpoints (StageSign: Reset, SetRace, Step; body = the handle CollectRoots adds)
    SpriteList stageMaterials;         // 0x098
    SpriteList colMaterials;            // 0x0ac
    SpriteList skyMaterials;            // 0x0c0
    TextureCacheState texCache;                    // 0x0d4
    ModelCacheState modelCache;                // 0x0f4
    float viewRadius;                       // 0x130: how far a cell lists its neighbours' objects (FillCells)
    std::vector<StageDerived*> gridEntries;     // 0x134
    std::vector<StageBase*> objectEntries;  // 0x144
    std::vector<ColHolder*> colModels;    // 0x154
    Vec3 gridMin;                           // 0x164
    Vec3 gridMax;                           // 0x170
    Vec3 gridSize;                          // 0x17c
    Vec3 cellSize;                          // 0x188
    int gridCols;                             // 0x194
    int gridRows;                             // 0x198
    StageCell* gridCells;                    // 0x19c: grid cells (0xb0 bytes each)
    StageScene scene;                       // 0x1a0 (0x19c bytes; its destructor is inlined here)
    int reset[20];                          // 0x33c: Reset per surface (a car on such a surface is stuck, > 1 = at once)
    Vec2 forceRange[20];                    // 0x38c: ForceRange per surface (LoadConfig; the x and y of Wheel::params)
    float bodyFriction[20];                 // 0x42c: BodyFriction per surface (R0-R4, T0-T9, S0-S4)
    float roughness[20];                    // 0x47c: Roughness per surface
    int sparks[20];                         // 0x4cc: Sparks per surface (friction sparks on)
    int splash[20];                         // 0x51c: Splash per surface
    int skidmark[20];                       // 0x56c: Skidmark per surface
    int effect1[20];                        // 0x5bc: Effect1 per surface
    int effect2[20];                        // 0x60c: Effect2 per surface
    ConfigVector4 splashColor[4];                 // 0x65c: SplashColor1-4
    float splashRate[4];                    // 0x69c: SplashRate1-4
    Sky* sky;                               // 0x6ac
    WeatherEffect* weatherEffect;                // 0x6b0
    Sprite cityGlowSprite;                  // 0x6b4
    Sprite cityFlareSprite;                 // 0x788
    int waterfallLoaded;                    // 0x85c: waterfall_1/2.tga loaded (LoadEffect)
    Texture* waterfallTex[2];               // 0x860
    int river1Loaded;                       // 0x868
    Texture* river1Tex[2];                  // 0x86c
    int river2Loaded;                       // 0x874
    Texture* river2Tex[2];                  // 0x878
    int lakeLoaded;                         // 0x880
    Texture* lakeFrames[0x20];              // 0x884: water_loop frames
    Texture* lakeTex;                       // 0x904: the first frame, the lake material's texture
    Sprite skidSprites[1];                  // 0x908
    Sprite* particleSprites[2];            // 0x9dc: one texture, two blendings: [0] additive (sparks), [1] alpha (dust, spray, tyre smoke, exhaust, window rain)
    Texture* carEnvTex;                     // 0x9e4: CarBodyEnv<stage>.tga (InitEnvironment)
    // The track recorder: CollectVisible 0x411170 calls AddPoint 0x4149d0 while 0x9e8 is set; AddPoint reads the body of the object
    // at 0x9ec and appends to the TrackPoint vector at 0x9f0.
    int trackRecording;                     // 0x9e8: CollectVisible adds a track point each frame while set
    class Car* trackObj;                    // 0x9ec: the recorded car
    // The vector destroys the 0x48-byte records through their scalar deleting destructor 0x4147a0; the insert is the out-of-line 0x416a40.
    std::vector<TrackPoint> trackPoints;              // 0x9f0
    float trackLength;                      // 0xa00
    int resetPointCount;                             // 0xa04
    ResetPoint* resetPoints;                // 0xa08: data/reset<N>.bin
    SplitGate splits[32];                   // 0xa0c: split gates, indexed by the number in the "splitNN" name
    int splitsPerLap;                            // 0x130c: number of split gates of a lap
    Vec3 starts[7];                         // 0x1310
    class LoadScreen* loadingLabel;         // 0x1364: loading label
    AiPath* aiPath;                           // 0x1368
    int animalRecord;                       // 0x136c: index of the path record (animalPaths) the animal walks, -1 = none
    int animalTime;                         // 0x1370: ms since the walk started
    int animalActive;                       // 0x1374: drawn (CollectVisible) and walking
    Vec3 animalPosition;              // 0x1378: the roaming animal's centre (Stage::LoadAnimal / ResetAnimal / AnimalWithin)
    Vec3    animalSide;                     // 0x1384: up x animalDir (the model's first row)
    Vec3    animalDir;                      // 0x1390: unit direction of the walked record
    float animalDistance;                   // 0x139c: distance walked along the record
    float animalPhase;                      // 0x13a0: animation phase (0..1, MeshSet::Interp)
    MeshSet* animalMesh;                    // 0x13a4: the roaming animal (LoadAnimal); its destructor 0x401c30 is MeshSet's
    std::vector<AnimalPath> animalPaths;       // 0x13a8
    TriCollector groundTrace;              // 0x13b8: the constructor sets limit (0x13e8) to 0x11
    // The save block of Stage::Save / LoadSaveBlock.
    int replayMode;                         // 0x13ec: Stage::SetReplayMode
    int animalLogCount;                     // 0x13f0: saved first (4 bytes)
    int animalLogCursor;                    // 0x13f4
    int animalLog[0x80];                    // 0x13f8: saved second, 0x200 bytes: 64 pairs {index into animalPaths, time}
    SoundSource* ambientTrack;              // 0x15f8: the stage's looping background sound
    AmbientSound* ambient;                  // 0x15fc: array of ambientCount events
    int ambientCount;                       // 0x1600
    // Only cleared (Stage::LoadSounds), never read.
    int unk1604;                            // 0x1604
    SampleHolder rollSounds[16];                // 0x1608
    SampleHolder groundSounds[16];              // 0x18c8
    SampleHolder slideSounds[16];               // 0x1b88
    SampleHolder brakeSounds[16];               // 0x1e48
    SampleHolder accelerationSounds[16];        // 0x2108
    std::string surfaceSounds[16];          // 0x23c8: R0-R4, T0-T9 Sound (the last one is not read from the ini)
    PaceNote* paceNotes;                      // 0x24c8: speech records of stage<N>.npf
    int paceNoteCount;                      // 0x24cc
    int positionalSoundCount;                  // 0x24d0
    SoundSource* positionalSounds;          // 0x24d4: positionalSoundCount positional sounds (stage<N>.spf)
    Vec3 commentTimes;                         // 0x24d8: s, from CommentTimes<difficulty>: a finish time below x / below y chooses the comment; z is not read
    int aiBaseTimes[10];                        // 0x24e4: ms
    int aiTimeSpread[10];                        // 0x250c: ms
};
extern char g_stageNumberText[];               // text of the stage number for file names [0x508440]
// Compile-time check of the offsets.
#include <stddef.h>
#ifdef RT_LAYOUT_CHECKS
typedef char StageOffsetCheck[(offsetof(Stage, waterfallLoaded) == 0x85c && offsetof(Stage, lakeFrames) == 0x884
                               && offsetof(Stage, lakeTex) == 0x904 && offsetof(Stage, skidSprites) == 0x908
                               && offsetof(Stage, carEnvTex) == 0x9e4) ? 1 : -1];
#endif
#endif
