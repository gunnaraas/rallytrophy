// ModelCacheState (0x3c bytes): the shared model/vertex-buffer cache of the Game (+0x139424), the Car (+0xfa0) and the Stage (+0xf4).
// 2026-12-15 (iteration 239): moved here from include/unk_4ade80.h (which includes this header at the old place); its constructor 0x4ade40 was
// CarModelCache::CarModelCache (include/unk_4ade40.h), and the Car's CarModelCache (include/unk_45e480.h) and the Stage's StModelCache
// (include/unk_40c9b0.h) were views of the class.
#ifndef MODEL_CACHE_H
#define MODEL_CACHE_H
#include <vector>
#include "rallytrophy.h"
class RenderDevice;
class ModelObject;
class CacheInsertList : public List<void*> {
public:
    void InsertAfter(Node* previous, void* mesh); // 0x4aed60
    void Reset();                                 // 0x4aecb0: recycles every node
};
// Typed view of CarModelCache's opaque storage; same 0x3c-byte layout.
class ModelCacheState {
public:
    int grouped;
    RenderDevice* device;
    List<void*> entries;
    // 2026-12-24 (iteration 341): the device's buffers (were std::vector<void*>).
    std::vector<class ModelUploadBuffer*> vertices;
    std::vector<ModelUploadBuffer*> indices;
    ModelCacheState();                 // 0x4ade40 (2026-12-15, iteration 239: was CarModelCache::CarModelCache, include/unk_4ade40.h)
    ~ModelCacheState();
    void Clear();
    void Preload(std::vector<ModelObject*> objects);
    void Release(ModelObject* object);
    void Add(void* mesh);
    void Reload(RenderDevice* renderer);
    // 2026-12-15 (iteration 240): BuildVertices / BuildIndices were ModelCacheUpload::UploadVertices / UploadIndices (include/unk_4ae4b0.h,
    // a view deriving this class). Old text:
#if 0
    void BuildVertices(unsigned count, unsigned char flags, std::vector<void*>* meshes);
    void BuildIndices(unsigned count, std::vector<void*>* meshes);
#endif
    void UploadVertices(int count, unsigned char flags, std::vector<void*>* meshes); // 0x4ae4b0
    void UploadIndices(int count, std::vector<void*>* meshes); // 0x4ae910
};
#endif
