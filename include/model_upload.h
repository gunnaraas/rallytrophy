#ifndef MODEL_UPLOAD_H
#define MODEL_UPLOAD_H
#include "rallytrophy.h"
#include "model_cache.h"
#include "shadow_updater.h"
#include "xstring_rep.h"
// Plugin buffer interface shared by vertex and index buffers.
class ModelUploadBuffer {
public:
    virtual void Slot0();
    virtual void* Lock(int start, int count, int flags);
    virtual int Unlock();
    virtual void Finish();
    virtual void SetVertices(int start, const void* vertices, int count);
};
struct MeshChunk;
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
#endif
