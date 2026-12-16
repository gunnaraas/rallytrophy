// Helper types for Stage::Stage (0x40c9b0). Layouts inferred from pseudocode/asm.
#ifndef UNK_40C9B0_H
#define UNK_40C9B0_H
#include <windows.h>
#include <vector>
#include <string>

class Sprite;
// 2026-12-15 (iteration 228): StTexCache is BmfTextures (include/texture_cache.h); old text:
#if 0
struct StTexCache {                    // Stage+0xd4 (0x20 bytes)
    StTexCache();                      // 0x4aee00
    ~StTexCache();                     // 0x4aee20
    void SetDetail(int level);         // 0x4aeec0
    BYTE d[0x14];
    int unk14;                         // 0x14: set to 1 by the Stage constructor
    BYTE d2[0x08];
};
#endif
#include "texture_cache.h"
typedef TextureCacheState StTexCache;  // Stage + 0xd4
// 2026-12-15 (iteration 239): StModelCache is ModelCacheState (include/model_cache.h: ctor 0x4ade40, dtor 0x4ade80, Preload 0x4ae070 takes a
// vector<ModelObject*> by value, Release 0x4ae0e0 the ModelObject, Reload 0x4ae1f0). Old text:
#if 0
struct StModelCache {                  // Stage+0xf4 (0x3c bytes)
    StModelCache();                    // 0x4ade40
    ~StModelCache();                   // 0x4ade80
    void Preload(std::vector<void*> objs); // 0x4ae070 (vector passed by value, callee pops)
    void Release(void* obj);           // 0x4ae0e0
    BYTE d[0x3c];
};
#endif
#include "model_cache.h"
typedef ModelCacheState StModelCache;  // Stage + 0xf4
// 2026-12-15 (iteration 229): StModelFile is ModelFile (unk_4af950.h) except for the materials list: Stage's list98 / listac / listc0 are StList stand-ins (see NOTES iteration 229), so the view stays.
struct StModelFile {                   // loaded .bmf (0x80 bytes, ctor 0x4af950, dtor 0x4afe20)
    StModelFile(const char* path, const char* dir, StTexCache* cache, void* materials, int flag);
    ~StModelFile();
    BYTE a[0x28];
    std::vector<void*> v28;            // 0x28 parts
    std::vector<void*> v38;            // 0x38
    std::vector<void*> v48;            // 0x48 objects
    float bounds[9];                   // 0x58 .. 0x7c
    int unk7c;                         // 0x7c (the original frame spaces the three model files 0x80 apart)
};
struct StCityLight {                   // 0x16c bytes
    StCityLight(void* src, StTexCache* tc, Sprite* a, Sprite* b); // 0x46eec0
    BYTE d[0x16c];
};
// 2026-12-15 (iteration 239): StColModel is ColHolder (include/unk_419f00.h: ctor 0x41b7f0, Update 0x41b9e0) and StColTree its ColModel
// (BuildTree 0x41b730); the Stage constructor includes unk_419f00.h. Old text:
#if 0
struct StColTree { void Build(int minTris); };   // 0x41b730
struct StColModel {                    // 0x34 bytes
    StColModel(void* part, int a);     // 0x41b7f0
    void Update();                     // 0x41b9e0
    StColTree* tree;
    BYTE d[0x30];
};
#endif
// 2026-12-15 (iteration 218): StBody is the CarBody (include/unk_41b9e0.h: ctor 0x41bab0, SetCollision2 / 3 0x41c990 / 0x41ca00, pos = SceneNode::position 0x14,
// size 0x284). Old text:
#if 0
struct StBody {                        // car rigid body (0x284 bytes)
    StBody(void* proto, float mass, const float* scale, const float* up); // 0x41bab0
    void SetCollision2(void* part);    // 0x41c990
    void SetCollision3(void* part);    // 0x41ca00
    BYTE pad[0x14];
    float pos[3];                      // 0x14
    BYTE tail[0x284 - 0x20];
};
#endif
// 2026-12-15 (iteration 240): StSign is U40A7B0Owner (include/unk_40a7b0.h: ctor 0x40a680, Sync 0x40a7f0; f4c = unk4c, body = m_target). Old text:
#if 0
struct StSign {                        // 0x68 bytes: sign / checkpoint-block object
    StSign();                          // 0x40a680
    void Sync();                       // 0x40a7f0
    float pos[3];                      // 0x00
    float mat[16];                     // 0x0c
    float f4c;                         // 0x4c
#if 0 // 2026-12-15 (iteration 218): the CarBody
    StBody* body;                      // 0x50
#endif
    class CarBody* body;               // 0x50
    BYTE pad[0x68 - 0x54];
};
#endif
// 2026-12-15 (iteration 240): StGridEntry is StageDerived (include/unk_414750.h: ctor 0x4147f0, d[1] = StageBase::node). Old text:
#if 0
struct StGridEntry {                   // 8 bytes
    StGridEntry(void* node);           // 0x4147f0
    int d[2];
};
#endif
struct StVirt {                        // scene object: slot 0 dtor, slot 7 prepare
    virtual ~StVirt();
    virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4();
    virtual void s5(); virtual void s6();
    virtual void Prepare(int x);       // slot 7 (+0x1c), called with 1
};
#if 0 // 2026-12-15 (iteration 237): MeshList::At (the Stage constructor reads the ModelObject's list)
struct StMeshList { void* At(int i); };           // 0x4a6800
#endif
#if 0 // 2026-12-15 (iteration 239): ModelObject::TintVertices 0x4a7b80 (the Stage constructor calls it on the model part); the camera parts are Cameras
struct StSceneObj { void Place(float* m); };      // 0x4a7b80
#endif
#if 0 // 2026-12-15 (iteration 237): unused view of ModelObject::RebuildTriangleCache 0x4a6d30 (no caller in the Stage TUs); also settles LoadConfig 0x411600 (symbol residue)
struct StSceneObj2 { void Refresh(); };           // 0x4a6d30
#endif
#if 0 // 2026-12-15 (iteration 237): SceneNode::Detach (the Stage constructor calls it on the node)
struct StShow { void Show(); };                   // 0x4b2b90
#endif
struct StStageRaw {                    // Stage methods of other modules
    void LoadConfig(const char* path); // 0x411600
    // 2026-12-15 (iteration 220): Cell and ScanEffects are Stage members now (include/stage.h); old lines:
#if 0
    void* Cell(float* pos);            // 0x411080
#endif
#if 0 // 2026-12-15 (iteration 237): Stage::AddSplit / Stage::AddStart (include/stage.h)
    void AddSplit(void* p);            // 0x4150b0
    void AddStart(void* p);            // 0x414fe0
#endif
#if 0 // 2026-12-15 (iteration 234): Stage::LoadReset 0x414b20 (include/stage.h)
    void F414b20();
#endif
#if 0 // 2026-12-15 (iteration 234): Stage::LoadSoundFiles 0x416260 (include/stage.h)
    void F416260();
#endif
    void Build();                      // 0x40fcc0
    void Fill();                       // 0x40f390
#if 0
    void ScanEffects();                // 0x410380
#endif
#if 0 // 2026-12-15 (iteration 240): Stage::LoadSounds 0x415370 (include/stage.h; StageSoundLoader view retired)
    void F415370();
#endif
#if 0 // 2026-12-15 (iteration 234): Stage::InitEnvironment 0x4137c0 (include/stage.h)
    void SetTextures(const std::string* dir); // 0x4137c0
#endif
#if 0 // 2026-12-15 (iteration 234): Stage::Load / Stage::Reset (include/stage.h; Stage::Stage calls them directly)
    void LoadAnimals();                // 0x416f30
    void Finish();                     // 0x417430
#endif
};
// StAiPath (ctor 0x49f910, Load 0x49faf0) was the stand-in for AiPath (unk_481390.h); unused since iteration 193.
#endif
