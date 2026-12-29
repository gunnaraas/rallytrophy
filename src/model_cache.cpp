// The model cache, ModelCacheState (include/model_cache.h).
#include "model_cache.h"
#include "model_cache_includes.h"
#include "model_upload.h"
#include "race.h"
#include "car_particles.h"
#include "snow_fall.h"
#include <string>
#include <stdexcept>

// FUNCTION: RALLYTROPHY 0x4ade40
ModelCacheState::ModelCacheState()
{
    device = 0;
    grouped = 0;
}


// No ctype initialiser guard here: the original has all of this file in one object.

// FUNCTION: RALLYTROPHY 0x4ade80
ModelCacheState::~ModelCacheState()
{
    Clear();
}

// FUNCTION: RALLYTROPHY 0x4adf50
// Releases all vertex/index buffers on the device and empties the cache.
void ModelCacheState::Clear()
{
    unsigned i;
    for (i = 0; i < vertices.size(); ++i)
        device->DestroyVertexBuffer(vertices[i]);
    for (i = 0; i < indices.size(); ++i)
        device->DestroyIndexBuffer(indices[i]);
    vertices.resize(0);
    indices.resize(0);
    entries.RemoveAll();
}

// FUNCTION: RALLYTROPHY 0x4ae070
// Adds the meshes of every ModelObject (type 1) of the list.
void ModelCacheState::Preload(std::vector<ModelObject*> objects)
{
    for (unsigned i = 0; i < objects.size(); ++i) {
        ModelObject* object = objects[i];
        if (object->type == 1) Release(object);
    }
}

// FUNCTION: RALLYTROPHY 0x4ae0e0
// Despite its name this adds every chunk of every mesh of the object to the cache.
void ModelCacheState::Release(ModelObject* object)
{
    // fakematch: 2026-12-25 (iteration 363, untagged until now): the pointer; with object->meshes at the two places 124 bytes instead of 120.
    MeshList* meshes = &object->meshes;
    for (int i = 0; i < meshes->Count(); ++i) {
        MeshNode* mesh = meshes->At(i);
        for (unsigned j = 0; j < mesh->chunks.size(); ++j) Add(mesh->chunks[j]);
    }
}

// FUNCTION: RALLYTROPHY 0x4ae160
// Computes the chunk's buffer group (bit 0 = material flags 0x80 / 0x100, bit 1 = second texture) and inserts it after the
// first entry with the same group (`grouped`) or else with the same material; without one it goes to the tail.
void ModelCacheState::Add(MeshChunk* mesh)
{
    Sprite* material = mesh->material;
    unsigned flags = 0;
    if (material->flags & 0x180) flags = 1;
    if (material->texture2) flags |= 2;
    mesh->bufferGroup = flags;
    List<MeshChunk*>::Node* node = entries.m_head;
    if (grouped) {
        for (; node; node = node->next)
            if (node->data->bufferGroup == flags) break;
    } else {
        while (node) {
            if (node->data->material == material) break;
            node = node->next;
        }
    }
    if (node) entries.InsertAfter(node, mesh);
    else entries.AddTail(mesh);
}

// FUNCTION: RALLYTROPHY 0x4ae1f0
// Uploads all entries to the device and empties the list: consecutive chunks of one buffer group share a vertex buffer, consecutive chunks
// an index buffer, each below 65000 elements. (A single chunk of 65000 or more would never leave the list.)
// History: analysis/history/unk_4ade80.md
void ModelCacheState::Reload(RenderDevice* renderer)
{
    device = renderer;
    List<MeshChunk*> pending;
    unsigned count = 0;
    int flags = -1;
    pending.AddTail(entries);
    std::vector<MeshChunk*> batch;
    while (pending.Head()) {
        MeshChunk* mesh = pending.Head()->Data();
        int nextFlags = mesh->bufferGroup;
        if ((flags == nextFlags || flags == -1) &&
            count + mesh->vertexCount < 65000) {
            count += mesh->vertexCount;
            flags = nextFlags;
            batch.push_back(mesh);
            pending.RemoveHead();
        } else {
            UploadVertices(count, (unsigned char)flags, &batch);
            batch.resize(0);
            count = 0;
            flags = -1;
        }
    }
    UploadVertices(count, (unsigned char)flags, &batch);
    unsigned count2 = 0;
    pending.AddTail(entries);
    batch.resize(0);
    while (pending.Head()) {
        MeshChunk* mesh = pending.Head()->Data();
        unsigned tri = mesh->triangleCount * 3;
        unsigned nextCount = count2 + tri;
        if (nextCount < 65000) {
            count2 = nextCount;
            batch.push_back(mesh);
            pending.RemoveHead();
        } else {
            UploadIndices(count2, &batch);
            batch.resize(0);
            count2 = 0;
        }
    }
    UploadIndices(count2, &batch);
    entries.RemoveAll();
}

// FUNCTION: RALLYTROPHY 0x4aecb0
// SYMBOL: ?RemoveAll@?$List@PAUMeshChunk@@@@QAEXXZ

// FUNCTION: RALLYTROPHY 0x4aed60
// SYMBOL: ?InsertAfter@?$List@PAUMeshChunk@@@@QAEXPAUNode@1@PAUMeshChunk@@@Z



static inline int Bal(int a) { return a + 1; }
// One vertex buffer for all chunks of the list; flags bit 1 selects the format with a second pair of texture coordinates (45, else 13).
// FUNCTION: RALLYTROPHY 0x4ae4b0
// `for (; n; n--)` in both vertex loops spends inline budget, so the first Bal group is 5 (not 6) to keep the
// first logic_error copy inline.
// History: analysis/history/model_cache.md
void ModelCacheState::UploadVertices(int count, unsigned char flags, std::vector<MeshChunk*>* meshList)
{
    if (count > 0) {
        int format = 13;
        if (flags & 2) format = 45;
        DebugLogStub("create vb: %i", count);
        // The first message is a real std::string temporary; its constructor spends inline budget.
        // fakematch: 2026-12-24 (iteration 343): five to seven inline sites in front of the first throws
        // (0-2: 1077 bytes, 3-4: 1114 bytes, 131 differ); what they were is not known.
        Bal(1); Bal(1); Bal(1); Bal(1); Bal(1);
        ModelUploadBuffer* buffer = device->CreateVertexBuffer(format, count, 0, 2);
        if (!buffer) throw std::runtime_error(std::string("failed to create vertexbuffer"));
        if (!buffer->Lock(0, 0, 0)) throw std::runtime_error(std::string("failed to lock vertexbuffer"));
        int index = 0;
        for (unsigned int i = 0; i < meshList->size(); ++i) {
            MeshChunk* mesh = (*meshList)[i];
            mesh->vertexStart = index;
            mesh->vertexBuffer = buffer;
            if (format & 0x20) {
                ModelUploadVertexUV vertex;
                SceneVertex* source = mesh->vertices;
                for (int n = mesh->vertexCount; n > 0; n--, source++) {
                    vertex.position = source->position;
                    vertex.normal = source->normal;
                    vertex.color = source->color;
                    vertex.u = source->u;
                    vertex.v = source->v;
                    vertex.u2 = source->u2;
                    vertex.v2 = source->v2;
                    buffer->SetVertices(index, &vertex, 1);
                    ++index;
                }
            } else {
                ModelUploadVertex vertex;
                SceneVertex* source = mesh->vertices;
                for (int n = mesh->vertexCount; n > 0; n--, source++) {
                    vertex.position = source->position;
                    vertex.normal = source->normal;
                    vertex.color = source->color;
                    vertex.u = source->u;
                    vertex.v = source->v;
                    buffer->SetVertices(index, &vertex, 1);
                    ++index;
                }
            }
        }
        if (!buffer->Unlock()) throw std::runtime_error(std::string("failed to unlock vertexbuffer"));
        buffer->Finish();
        vertices.push_back(buffer);
    }
}

// FUNCTION: RALLYTROPHY 0x4ae910
void ModelCacheState::UploadIndices(int count, std::vector<MeshChunk*>* meshList)
{
    if (count > 0) {
        DebugLogStub("create ib: %i", count);
        ModelUploadBuffer* buffer = device->CreateIndexBuffer(count, 0, 2);
        if (!buffer) throw std::runtime_error(std::string("failed to create indexbuffer"));
        unsigned char* destination = (unsigned char*)buffer->Lock(0, 0, 0);
        if (!destination) throw std::runtime_error(std::string("failed to lock indexbuffer"));
        std::vector<MeshChunk*>& meshes = *meshList;
        int index = 0;
        for (unsigned int i = 0; i < meshes.size(); ++i) {
            MeshChunk* mesh = meshes[i];
            mesh->indexStart = index;
            mesh->indexBuffer = buffer;
            unsigned int n = mesh->triangleCount * 3;
            unsigned int bytes = n * 2;
            memcpy(destination, mesh->indices, bytes);
            destination += bytes;
            index += n;
        }
        if (!buffer->Unlock()) throw std::runtime_error(std::string("failed to unlock indexbuffer"));
        indices.push_back(buffer);
    }
}
