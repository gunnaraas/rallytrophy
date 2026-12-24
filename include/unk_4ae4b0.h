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
// 2026-12-24 (iteration 343): ModelBufferVector is retired (nothing uses it). Previous lines: commit 8124cf5a.
// Adds operations to the existing cache layout without changing its storage.
struct MeshChunk;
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
// The two vertex formats of the uploaded buffers: a SceneVertex without and with the second texture's coordinates.
struct ModelUploadVertex {
    Vec3 position;                     // 0x00
    Vec3 normal;                       // 0x0c
    unsigned long color;               // 0x18
    float u, v;                        // 0x1c
};
struct ModelUploadVertexUV {
    Vec3 position;                     // 0x00
    Vec3 normal;                       // 0x0c
    unsigned long color;               // 0x18
    float u, v;                        // 0x1c
    float u2, v2;                      // 0x24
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
// 2026-12-24 (iteration 343): MeshBufferSlots was the end of the MeshChunk (include/mesh_chunk.h). Previous lines: commit 8124cf5a.
#endif
