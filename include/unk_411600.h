#ifndef UNK_411600_H
#define UNK_411600_H
#include <string>
// Stage (the object built by 0x40c9b0, stage number at +4): race scene configuration parser.
// Members are named after the ini keys LoadConfig reads. Offsets 0x00-0x03 and the pads are unknown.
enum StageWeather { // the stage ini's WeatherEffect; InitEnvironment 0x4137c0 creates RainEffect for 1 and SnowFall for 2 (names ours)
    WEATHER_NONE,
    WEATHER_RAIN,
    WEATHER_SNOW
};

class StageConfigLoader {
public:
    void LoadConfig(const char* path);   // 0x411600: Animal*/Fog*/Color/Dynamics/Sound keys, then CPU split times
    char pad0[4];
    int stageNumber; // 0x4
    std::string stageName; // 0x8
    // Unknown gap. LoadConfig's register/operand choices depend on the unit's symbol table (NOTES.md iteration 108);
    // it was exact with this gap split in six pads until 2026-12-09, when SoundFlags became SOUND_CHANGED_* bits.
#if 0 // 2026-12-15 (iteration 239): the first word is the Stage's sky object (include/stage.h: Stage::obj18)
    char pad18[0x188];
#endif
    // fakematch: 2026-12-15 (iteration 239): a real Stage word typed (LoadConfig does not read it): LoadConfig 0x411600 is the symbol-count
    // tie (the StColModel / StColTree retirement in include/unk_40c9b0.h flipped it; exact at +1 and -1, not at 0, +2..+5, -2..-4).
    SceneNode* obj18;                  // 0x18
#if 0 // 2026-12-15 (iteration 240): four real Stage words typed (see the fakematch line below)
    char pad1c[0x184];
#endif
    // fakematch: 2026-12-15 (iteration 240): four more real Stage words typed (include/stage.h: unk130, gridCols, gridRows, cells19c; LoadConfig
    // does not read them), +5 declarations: the StSign / U40A7B0Target retirement (include/unk_40c9b0.h, unk_40a7b0.h) flipped LoadConfig 0x411600;
    // k-probes: exact at +5, +8, +10, off at +1..+4, +6, +7, +9.
    char pad1c[0x130 - 0x1c];
    float unk130;                      // 0x130
#if 0 // 2026-12-20 (iteration 281): three real Stage words typed (see the fakematch line below). Old line:
    char pad134[0x194 - 0x134];
#endif
    // fakematch: 2026-12-20 (iteration 281): the grid vectors typed (include/stage.h: vec170 grid max, vec17c extent, vec188 cell size; LoadConfig
    // does not read them), +3 declarations: SceneTransform::Row / Row const (include/scene_object.h) and the row accessors through them flipped
    // LoadConfig 0x411600; k-probes: exact at +3, +5, +6, +7, off at +1, +2, +4, +8.
#if 0 // 2026-12-20 (iteration 283): one more real Stage word typed (see the fakematch line below). Old line (6fad110):
    char pad134[0x170 - 0x134];
#endif
    // 2026-12-24 (iteration 340): the grid origin vec164 (Stage::vec164 in stage.h) is padding again: LoadConfig does not read it, and the member was here
    // only for its declaration (iteration 283). Previous lines: commit 14e29c31.
    char pad134[0x170 - 0x134];
    float vec170[3];                   // 0x170: grid max
    float vec17c[3];                   // 0x17c: grid extent
    float vec188[3];                   // 0x188: grid cell size
    int gridCols;                      // 0x194
    int gridRows;                      // 0x198
    class StageLoader* cells19c;       // 0x19c: grid cells
    float flareAlphaScale; // 0x1a0
    int fogMode; // 0x1a4
    char fogB, fogG, fogR; unsigned char fogA; // 0x1a8: fog colour bytes (FogColor rounded, 0 at 0x1ab)
    float fogRange[2]; // 0x1ac
    float fogDensity; // 0x1b4
    float skidMarkColor[3]; // 0x1b8
    float ambientColor[3]; // 0x1c4
    float sunColorStatic[3]; // 0x1d0
    float sunColorDynamic[3]; // 0x1dc
    float shadowRange[2]; // 0x1e8
    float shadowScale[2]; // 0x1f0
    float particleColor[4]; // 0x1f8
    float interiorWindowColor[4]; // 0x208
    int lensFlare; // 0x218
    std::string lensFlareSettings; // 0x21c
    int weatherEffect; // 0x22c: StageWeather
    float driveLightIntensity; // 0x230
    float animalSpeed[2]; // 0x234
    float animalAnimationSpeed; // 0x23c
    float animalActivateDistance; // 0x240
    float animalScareDistance; // 0x244
    float animalPropability; // 0x248
    int dynamics[20]; // 0x24c: R0-R4, T0-T9, S0-S4
    float elasticity[20]; // 0x29c: R0-R4, T0-T9, S0-S4
    char pad2ec[0x50];
    int reset[20]; // 0x33c: R0-R4, T0-T9, S0-S4
    float forceRange[20][2]; // 0x38c: R0-R4, T0-T9, S0-S4
    float bodyFriction[20]; // 0x42c: R0-R4, T0-T9, S0-S4
    float roughness[20]; // 0x47c: R0-R4, T0-T9, S0-S4
    int sparks[20]; // 0x4cc: R0-R4, T0-T9, S0-S4
    int splash[20]; // 0x51c: R0-R4, T0-T9, S0-S4
    int skidmark[20]; // 0x56c: R0-R4, T0-T9, S0-S4
    int effect1[20]; // 0x5bc: R0-R4, T0-T9, S0-S4
    int effect2[20]; // 0x60c: R0-R4, T0-T9, S0-S4
    float splashColor[4][4]; // 0x65c
    float splashRate[4]; // 0x69c
#if 0 // 2026-12-15 (iteration 236): the first two words are the Stage's sky and weather effect (include/stage.h: Stage::sky 0x6ac, obj6b0)
    char pad6ac[0x1d1c];
#endif
    // fakematch: 2026-12-15 (iteration 236): two real Stage words typed (LoadConfig does not read them): LoadConfig 0x411600 is the
    // symbol-count tie (the camera-class headers flipped it); exact for 1..3 more declarations before it, these two are +2.
    class Sky* sky;                    // 0x6ac
    class WeatherEffect* weather;      // 0x6b0: SnowFall / Rain
#if 0 // 2026-12-15 (iteration 244): four real Stage words typed (see the fakematch line below)
    char pad6b4[0x1d14];
#endif
    // fakematch: 2026-12-15 (iteration 244): four real Stage members typed (include/stage.h: waterfallLoaded, waterfallTex, river1Loaded,
    // river1Tex; LoadConfig does not read them), +5 declarations: rallytrophy.h's opaque NetSession became a forward declaration and flipped
    // LoadConfig 0x411600; k-probes then: exact at +5, +8, off at +1..+4, +6, +7.
    char pad6b4[0x85c - 0x6b4];
    int waterfallLoaded;               // 0x85c: waterfall_1/2.tga loaded (StageScene::LoadEffect)
    class Texture* waterfallTex[2];    // 0x860
    int river1Loaded;                  // 0x868
    class Texture* river1Tex[2];       // 0x86c
#if 0 // 2026-12-15 (iteration 245): four more real Stage members typed (see the fakematch line below)
    char pad874[0x23c8 - 0x874];
#endif
    // fakematch: 2026-12-15 (iteration 245): four more real Stage members typed (include/stage.h: river2Loaded, river2Tex, lakeLoaded,
    // lakeFrames; LoadConfig does not read them), +4 declarations: ModelObject::FirstMesh (ModelFilePart retired) added one declaration (exact
    // again with +2), then AiBody / LoadTask / SessionObject left include/unk_481390.h; k-probes then: exact at +2, +4, off at +1, +3, +5, +6.
    int river2Loaded;                  // 0x874
    class Texture* river2Tex[2];       // 0x878
    int lakeLoaded;                    // 0x880
    class Texture* lakeFrames[0x20];   // 0x884: water_loop frames
#if 0 // 2026-12-16 (iteration 246): the first word is the Stage's lakeTex (see the fakematch line below)
    char pad904[0x23c8 - 0x904];
#endif
    // fakematch: 2026-12-16 (iteration 246): three more real Stage members typed (include/stage.h: lakeTex 0x904, npfRecs 0x24c8, npfCount 0x24cc;
    // LoadConfig does not read them), +3 declarations: OverlayImage left include/unk_481390.h and rallytrophy.h's LoadingScreen declares SetBlend
    // (net -11 here) and flipped LoadConfig 0x411600; k-probes then: exact at +3, off at +1, +2, +4.
    class Texture* lakeTex;            // 0x904: the first lake frame
#if 0 // 2026-12-16 (iteration 247): two real Stage words typed (see the fakematch line below)
    char pad908[0x23c8 - 0x908];
#endif
    // fakematch: 2026-12-16 (iteration 247): two more real Stage members typed (include/stage.h: carEnvTex 0x9e4, trackRecording 0x9e8;
    // LoadConfig does not read them), +3 declarations: StageScene's pad0 became flareAlphaScale / fogMode (include/unk_40c830.h, +1) and
    // flipped LoadConfig 0x411600; k-probes then: exact at +2, +3, +4, off at +1, +5, +6, +7.
    char pad908[0x9e4 - 0x908];
    class Texture* carEnvTex;          // 0x9e4: CarBodyEnv<stage>.tga
    int trackRecording;                // 0x9e8: Stage::CollectVisible adds a track point each frame while set
#if 0 // 2026-12-17 (iteration 254): four real Stage words typed (see the fakematch line below)
    char pad9ec[0x23c8 - 0x9ec];
#endif
    // fakematch: 2026-12-17 (iteration 254): four more real Stage members typed (include/stage.h: unka00 0xa00, checkpointCount 0xa04, arra08
    // 0xa08, sectionCount 0x130c; LoadConfig does not read them), +6 declarations: MeshPoint / MV became Vec3 and MSPart was retired
    // (include/mesh_set.h, unk_401cf0.h) and flipped LoadConfig 0x411600; k-probes then: exact at +6, off at +1..+5, +7..+12.
#if 0 // 2026-12-23 (iteration 324): one more real Stage word typed (see the fakematch line below). Old line:
    char pad9ec[0xa00 - 0x9ec];
#endif
    // fakematch: 2026-12-23 (iteration 324): one more real Stage member typed (include/stage.h: trackObj; LoadConfig does not read it), +1
    // declaration: the retired TriVector and the new TriCollector members (include/unk_418570.h) moved LoadConfig 0x411600; k-probes then:
    // exact at +1, +6, +8, +9, +10, +13, off at the rest of -8..+15 (the two unused externs of unk_411170.cpp are -2: off).
    struct TrackObj* trackObj;         // 0x9ec: the recorded object
    char pad9f0[0xa00 - 0x9f0];
    int unka00;                        // 0xa00
    int checkpointCount;               // 0xa04
    struct PlaceRec* arra08;           // 0xa08: checkpoint gates of data/reset<N>.bin
    char pada0c[0x130c - 0xa0c];
    int sectionCount;                  // 0x130c: splits per section
#if 0 // 2026-12-22 (iteration 308): six real Stage members typed (see the fakematch line below). Old line:
    char pad1310[0x23c8 - 0x1310];
#endif
    // fakematch: 2026-12-22 (iteration 308): six more real Stage members typed (include/stage.h: loadingLabel, aiPath, animalRecord,
    // animalTime, animalActive, vec1378, used there by the loading screen, the AI and Stage::UpdateAnimal 0x417540; LoadConfig does not read them):
    // TriCollector::SetSphere / SetBox (include/unk_418570.h) and Camera::Fov()'s local (include/view_object.h) moved LoadConfig 0x411600.
    // The tie cannot be made robust in the source, comment above LoadConfig (iteration 308).
    char pad1310[0x1364 - 0x1310];
    int loadingLabel;                  // 0x1364
    class AiPath* aiPath;              // 0x1368
    int animalRecord;                  // 0x136c: index of the path record the animal walks, -1 = none
    int animalTime;                    // 0x1370: ms since the walk started
    int animalActive;                  // 0x1374: drawn and walking
    float vec1378[3];                  // 0x1378: the animal's centre
    char pad1384[0x23c8 - 0x1384];
    std::string sounds[15]; // 0x23c8: R0-R4, T0-T9 Sound
#if 0 // 2026-12-15 (iteration 241): the last two words are the Stage's point sounds (see the fakematch line below)
    char pad24b8[0x20];
#endif
    // fakematch: 2026-12-15 (iteration 241): two real Stage words typed (include/stage.h: pointCount, sounds24d4; LoadConfig does not
    // read them), +2 declarations: GameView / StageTable left include/unk_481390.h and flipped LoadConfig 0x411600; k-probes then:
    // exact at +2, +3, +6, off at +1, +4, +5, +7, +8.
#if 0 // 2026-12-16 (iteration 246): the last two words before pointCount are the Stage's speech records (see the fakematch line at lakeTex)
    char pad24b8[0x18];
#endif
    char pad24b8[0x10];
    SurfaceZone* npfRecs;                   // 0x24c8: speech records of stage<N>.npf
    int npfCount;                      // 0x24cc
    int pointCount;                    // 0x24d0
    SoundSource* sounds24d4;           // 0x24d4: pointCount positional sounds (stage<N>.spf)
    float commentTimes[3]; // 0x24d8
    int cpuSplitMs[10]; // 0x24e4: CPUSplit0-9 for the difficulty level, in ms
    int cpuSplitScaledMs[10]; // 0x250c: same, times the per-level factor
};
#endif
