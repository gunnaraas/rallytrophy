#ifndef UNK_4AE4B0_H
#define UNK_4AE4B0_H
#include "rallytrophy.h"
#if 0 // 2026-12-15 (iteration 239): the cache is ModelCacheState (include/model_cache.h; unk_4ade40.h was its CarModelCache view)
#include "unk_4ade40.h"
#endif
#include "model_cache.h"
#include "unk_4b9d30.h"
#include "xstring_rep.h"         // 2026-12-17 (iteration 261): ModelUploadCreateMessage's shared std::string part
// Plugin buffer interface shared by vertex and index buffers.
class ModelUploadBuffer {
public:
    virtual void Slot0();
    virtual void* Lock(int start, int count, int flags);
    virtual int Unlock();
    virtual void Finish();
    virtual void SetVertices(int start, const void* vertices, int count);
};
// 2026-12-24 (iteration 341): ModelUploadDevice was the RenderDevice (include/rallytrophy.h). Previous lines: commit 14e29c31.
class ModelBufferVector : public std::vector<ModelUploadBuffer*> {
public:
    void Insert(iterator pos, int count, ModelUploadBuffer* const& buffer); // 0x4bc680
};
// Adds operations to the existing cache layout without changing its storage.
class DynamicMesh;
// 2026-12-15 (iteration 240): ModelCacheUpload is retired: UploadVertices / UploadIndices are ModelCacheState members (include/model_cache.h;
// ModelCacheState::Reload calls them with its batch of cache entries). Old text:
#if 0
#if 0 // 2026-12-15 (iteration 239)
class ModelCacheUpload : public CarModelCache {
#endif
class ModelCacheUpload : public ModelCacheState {
public:
    void UploadVertices(int count, unsigned char flags, std::vector<Mesh*>* meshes);
    void UploadIndices(int count, std::vector<Mesh*>* meshes);
};
#endif
// 0x24-byte upload format: first nine words of a ShadowVertex.
struct ModelUploadVertex {
    int words[9];
    ~ModelUploadVertex() {}
};
struct ModelUploadVertexUV {
    int words[11];
    ~ModelUploadVertexUV() {}
};
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-17 (iteration 261): the allocator/ptr/len/res members (were ptr, size, capacity) and the destructor's TidyIn are the
// shared XStringRep (include/xstring_rep.h); the destructor is <xstring>'s `~basic_string() {_Tidy(true); }` shape instead of
// the real destructor called through a cast. No function uses this stand-in at present (no bytes involved). Old lines:
#if 0
struct ModelUploadCreateMessage {
    ModelUploadCreateMessage(const char* s, const std::allocator<char>& a = std::allocator<char>()) : alloc(a) { Tidy(false); Assign(s, strlen(s)); }
    ~ModelUploadCreateMessage() { ((std::string*)this)->~basic_string(); }
#endif
// 2026-12-24 (iteration 336): ModelUploadCreateMessage (unused) is retired. Previous lines: commit f36ec135.
// Mesh +0x28..+0x37: where the mesh's data landed in the shared vertex and index buffers.
struct MeshBufferSlots {
    int vertexStart;                   // 0x28: first vertex in vertexBuffer
    int indexStart;                    // 0x2c: first index in indexBuffer
    ModelUploadBuffer* vertexBuffer;   // 0x30
    ModelUploadBuffer* indexBuffer;    // 0x34
};
#endif
