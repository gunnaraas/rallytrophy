// CarModelCache (G9). Only the ctor is attempted exactly; the rest need VC6 std::list/vector EH instantiations.
// 2026-12-15 (iteration 239): the class is ModelCacheState (include/model_cache.h); the member constructors (List, the two vectors) are
// the inline ones, so the stores are the compiler's. The old view (include/unk_4ade40.h) and body follow, disabled.
#if 0
#include "unk_4ade40.h"

/* FUNCTION (retired 2026-12-15, iteration 239: now ModelCacheState::ModelCacheState below): RALLYTROPHY 0x4ade40 */
CarModelCache::CarModelCache()
{
    char u2, u; // original stores uninitialized bytes into the two flags
    listHead = 0;
    *(volatile char*)&b1c = u;
    listTail = 0;
    freeList = 0;
    freeCnt = 0;
    v20 = 0;
    v24 = 0;
    v28 = 0;
    b2c = u2;
    v30 = 0;
    usedCnt = 0;
    v34 = 0;
    v38 = 0;
    device = 0;
    f0 = 0;
}
#endif
#include "model_cache.h"
#include "unk_4ade80.h"
#include "unk_4ae4b0.h"
#include "unk_481390.h"
#include "unk_47c460.h"
#include "unk_474c50.h"
#include <string>
#include <stdexcept>

// FUNCTION: RALLYTROPHY 0x4ade40
ModelCacheState::ModelCacheState()
{
    device = 0;
    grouped = 0;
}


// 2026-12-24 (units): from here on the former src/unk_4ade80.cpp, the same object of the original (no ctype guard between them).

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
// Queues the meshes of every object whose state is 1.
void ModelCacheState::Preload(std::vector<ModelObject*> objects)
{
    for (unsigned i = 0; i < objects.size(); ++i) {
        ModelObject* object = objects[i];
        if (object->type == 1) Release(object);
    }
}

// FUNCTION: RALLYTROPHY 0x4ae0e0
// Adds every sub-mesh of every mesh of the object to the cache.
void ModelCacheState::Release(ModelObject* object)
{
    MeshList* meshes = &object->meshes;
    for (int i = 0; i < meshes->Count(); ++i) {
        MeshNode* mesh = meshes->At(i);
        for (unsigned j = 0; j < mesh->chunks.size(); ++j) Add(mesh->chunks[j]);
    }
}

// FUNCTION: RALLYTROPHY 0x4ae160
// Computes the mesh group key (bit0 = special render flags, bit1 = textured) and inserts it after the first entry
// with the same key (grouped) or the same material, else at the tail.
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
// Phase-2 pop uses PopHeadC: prev read per arm and the else arm re-reading next into a local keeps the m_head store
// ahead of the cmp. Phase 1 uses PopHeadB (block-scoped prev per arm); CacheMesh is a typed view cast at each use,
// not a local.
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
typedef void Generated_4aecb0();

// FUNCTION: RALLYTROPHY 0x4aed60
// SYMBOL: ?InsertAfter@?$List@PAUMeshChunk@@@@QAEXPAUNode@1@PAUMeshChunk@@@Z
typedef void Generated_4aed60();


// 2026-12-24 (units): from here on the former src/unk_4ae4b0.cpp, the same object of the original (no ctype guard between them).
// 2026-12-24 (iteration 343): the batches are vectors of MeshChunk and both functions use its members (include/mesh_chunk.h).
// 2026-12-04 readability: UploadIndices writes Mesh +0x2c/+0x34 through MeshBufferSlots; buffer vectors addressed as &b1c/&b2c (no char* arithmetic). UploadVertices mesh slots and payload int* walk stay raw: typed forms cost a register (DIFF).

// Mesh is already declared in the renderer headers; access its unnamed buffer
// fields at +0x28..+0x34 through the existing 0x38-byte storage.
// 2026-12-17 (iteration 262): AStr retired: UploadVertices' first message is a real std::string (see there). Old text:
#if 0
// First error string: ctor with out-of-line _Tidy and assign(const char*, n).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct AStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    void Tidy(bool b);
    void Assign(const char* s, unsigned int n);
    AStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); Assign(s, strlen(s)); }
    ~AStr() { Tidy(true); }
};
#pragma comment(linker, "/alternatename:?Tidy@AStr@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?Assign@AStr@@QAEXPBDI@Z=?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z")
#endif

static inline int Bal(int a) { return a + 1; }
// FUNCTION: RALLYTROPHY 0x4ae4b0
// `for (; n; n--)` in both vertex loops spends inline budget, so the first Bal group is 5 (not 6) to keep the
// first logic_error copy inline.
// History: analysis/history/unk_4ae4b0.md
// 2026-12-17 (iteration 262): with the first message as a real std::string the first group is one Bal (see the throw).
// 2026-12-15 (iteration 240): was ModelCacheUpload::UploadVertices with a std::vector<Mesh*>*; the batch holds the cache entries (void*).
void ModelCacheState::UploadVertices(int count, unsigned char flags, std::vector<MeshChunk*>* meshList)
{
    if (count > 0) {
        int format = 13;
        if (flags & 2) format = 45;
        DebugLogStub("create vb: %i", count);
        // 2026-12-17 (iteration 262): the first message is a real std::string temporary (was `*(std::string*)&AStr(...)`, a cast
        // between unrelated types); the real constructor spends inline budget the AStr stand-in did not, so the first Bal group
        // shrinks from five calls to one (1-4 are exact, 0 gives 1077 B / 851, 5 gives 1113 B / 829, 6 gives 1115 / 477). Old lines:
#if 0
        Bal(1); Bal(1); Bal(1); Bal(1); Bal(1);
        ModelUploadBuffer* buffer = ((ModelUploadDevice*)device)->CreateVertices(format, count, 0, 2);
        // 2026-12-24 (tools/linkcheck.py): the ThrowInfo behind every throw here names .?AVruntime_error@std@@; was std::logic_error. Previous lines: commit acb60c81.
        if (!buffer) throw std::runtime_error(*(std::string*)&AStr("failed to create vertexbuffer"));
#endif
        // 2026-12-24 (iteration 343): the vertices are copied member by member from the SceneVertex (were int words) and the buffer is appended by
        // push_back; the ballast is 5 calls (was 13). fakematch: 2026-12-24 (iteration 343): five to seven inline sites in front of the first throws
        // (0-2: 1077 bytes, 3-4: 1114 bytes, 131 differ); what they were is not known. Previous lines: commit 8124cf5a.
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
// 2026-12-15 (iteration 240): was ModelCacheUpload::UploadIndices with a std::vector<Mesh*>*.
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
        std::vector<ModelUploadBuffer*>& buffers = indices; // 2026-12-15 (iteration 239): ModelCacheState::indices (was &b2c)
        buffers.push_back(buffer);
    }
}

// 2026-12-24 (iteration 343): 0x4aecb0 is marked in src/unk_4ade80.cpp, whose object emits the instance (include/list.h). Previous lines: commit 8124cf5a.
