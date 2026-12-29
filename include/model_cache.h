// ModelCacheState (0x3c bytes): the shared model/vertex-buffer cache of the Game (+0x139424), the Car (+0xfa0) and the Stage (+0xf4).
#ifndef MODEL_CACHE_H
#define MODEL_CACHE_H
#include <vector>
#include "rallytrophy.h"
class RenderDevice;
class ModelObject;
struct MeshChunk;
class ModelCacheState {
public:
    int grouped;
    RenderDevice* device;
    List<MeshChunk*> entries;
    std::vector<class ModelUploadBuffer*> vertices;
    std::vector<ModelUploadBuffer*> indices;
    ModelCacheState();                 // 0x4ade40
    ~ModelCacheState();
    void Clear();
    void Preload(std::vector<ModelObject*> objects);
    void AddObject(ModelObject* object);
    void Add(MeshChunk* mesh);
    void Upload(RenderDevice* renderer);
    void UploadVertices(int count, unsigned char flags, std::vector<MeshChunk*>* meshes); // 0x4ae4b0
    void UploadIndices(int count, std::vector<MeshChunk*>* meshes); // 0x4ae910
};
#endif
