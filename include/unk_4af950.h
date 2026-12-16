#ifndef UNK_4AF950_H
#define UNK_4AF950_H
// ModelFile (.bmf loader, 0x4af950 constructor .. 0x4b2360): the one definition of the loader class.
// 2026-12-14 (iteration 175): unified from four views: ModelFile here (readers + layout of the track/part vectors),
// BmfReader/BmfMaterialMethods of unk_4af960.h (constructor, fields), ModelLoader of unk_4b13c0.h (mesh chunk
// readers, Attach 0x4b2530) and ModelFile of unk_4b1af0.h (batch readers; its ModelOut destination is SceneEntry).
// Layout from 0x4af950/0x4afe20; see analysis/range-4a9b60.md
#include "unk_4af960.h"
#include "unk_4b83a0.h"
#include "car_list.h"                // 2026-12-16 (iteration 246): CarList, the material list

int __fastcall FUN_004a5fc0(File* file); // File::Tell
#if 0 // 2026-12-15 (iteration 245): ModelFilePart is ModelObject (the parts are ModelObject*)
class ModelFilePart;                  // a root model part (include/unk_45e480.h; the ModelObject seen from the car)
#endif
class ModelObject;                    // include/model_object.h
class SceneNode;                      // include/scene_object.h

class ModelFile {
public:
#if 0
    ModelFile(const char* path, const char* dir, BmfTextures* textures, List<Sprite*>* materials, int flags); // 0x4af950
#endif
#if 0 // 2026-12-16 (iteration 246): the material list is CarList<Sprite*> (the Car's lists; the car call sites cast &materials to List<Sprite*>*)
    ModelFile(const char* path, const char* dir, TextureCacheState* textures, List<Sprite*>* materials, int flags); // 0x4af950
#endif
    ModelFile(const char* path, const char* dir, TextureCacheState* textures, CarList<Sprite*>* materials, int flags); // 0x4af950
    ~ModelFile();                  // 0x4afe20
    void ReadMaterialList(File*);  // 0x4afec0
    Sprite* ReadMaterial(File*);   // 0x4b0180
    void ReadTrack(File*);         // 0x4b0920
    void ReadBlock(File*, unsigned int*); // 0x4b0a30
    void ReadHierarchy(File*);     // 0x4b0cd0
    void ReadMesh(File*);          // 0x4b0e90 (a hierarchy MESH node)
    SceneEntry* ReadMeshChunk(File* file, unsigned int size); // 0x4b13c0 (the MODEL chunk inside a MESH node)
    void ReadLight(File*);         // 0x4b1640
    void ReadCamera(File*);        // 0x4b18b0
    void ReadCamera2(File*);       // 0x4b19b0
    void ReadBatch(File* file, SceneEntry* out);      // 0x4b1af0
    void ReadBatchSmall(File* file, SceneEntry* out); // 0x4b1ec0
    void ReadVertices(File* file, SceneEntry* out);   // 0x4b2290
    void ReadPolylist(File* file, SceneEntry* out);   // 0x4b2330
    void Attach(void* obj, int parent);               // 0x4b2530
#if 0
    BmfTextures* textures;         // 0x00
#endif
    TextureCacheState* textures;   // 0x00
#if 0 // 2026-12-16 (iteration 246): CarList<Sprite*>
    List<Sprite*>* materials;      // 0x04: the shared material list
#endif
    CarList<Sprite*>* materials;   // 0x04: the shared material list (the Car's materials; the stage passes its list98)
    BmfString path;                // 0x08: texture directory
    std::vector<void*> materialRefs;  // 0x18 (begin 0x1c, end 0x20)
#if 0 // 2026-12-15 (iteration 244): one ModelFile (the Car's copy in include/unk_45e480.h is retired): the readers' element types
    std::vector<EntryMesh*> parts; // 0x28: the root meshes (Attach with no parent; Attach reaches the out-of-line Ins through MeshVec, whose implicit ctor would not inline here)
    std::vector<void*> blocks, objects; // 0x38, 0x48
#endif
#if 0 // 2026-12-15 (iteration 245): ModelFilePart is ModelObject
    std::vector<ModelFilePart*> parts; // 0x28: the root nodes (Attach with no parent), read as model parts by the car, MeshSet::Load and the stage
#endif
    std::vector<ModelObject*> parts;   // 0x28: the root nodes (Attach with no parent), read as model parts by the car, MeshSet::Load and the stage
    std::vector<void*> blocks;     // 0x38
    std::vector<SceneNode*> objects; // 0x48: every node of the file (Attach; the users delete them through the virtual destructor)
    Vector3 trackA, trackB, trackC; // 0x58, 0x64, 0x70
    bool enabled;                  // 0x7c
};
#endif
