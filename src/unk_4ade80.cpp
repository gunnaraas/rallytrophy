#include "unk_4ade80.h"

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
        ((CacheBufferDevice*)device)->ReleaseVertices(vertices[i]);
    for (i = 0; i < indices.size(); ++i)
        ((CacheBufferDevice*)device)->ReleaseIndices(indices[i]);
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
void ModelCacheState::Add(void* mesh)
{
    CacheMaterial* material = ((CacheMesh*)mesh)->material;
    unsigned flags = 0;
    if (material->renderFlags & 0x180) flags = 1;
    if (material->textured) flags |= 2;
    ((CacheMesh*)mesh)->flags = flags;
    List<void*>::Node* node = entries.m_head;
    if (grouped) {
        for (; node; node = node->next)
            if (((CacheMesh*)node->data)->flags == flags) break;
    } else {
        while (node) {
            if (((CacheMesh*)node->data)->material == material) break;
            node = node->next;
        }
    }
    if (node) ((CacheInsertList*)&entries)->InsertAfter(node, mesh);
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
    CachePendingList pending;
    unsigned count = 0;
    int flags = -1;
    List<void*>::Node* node;
    for (node = entries.m_head; node; node = node->next) { void* d = node->data; pending.AddTail(d); }
    CacheBatch batch;
    while (pending.m_head) {
        void* mesh = pending.m_head->data;
        int nextFlags = ((CacheMesh*)mesh)->flags;
        if ((flags == nextFlags || flags == -1) &&
            count + ((CacheMesh*)mesh)->vertexCount < 65000) {
            count += ((CacheMesh*)mesh)->vertexCount;
            flags = nextFlags;
            batch.Insert(batch.end(), mesh);
            pending.PopHeadB();
        } else {
            UploadVertices(count, (unsigned char)flags, &batch);
            batch.Resize(0);
            count = 0;
            flags = -1;
        }
    }
    UploadVertices(count, (unsigned char)flags, &batch);
    unsigned count2 = 0;
    for (node = entries.m_head; node; node = node->next) { void* d = node->data; pending.AddTail(d); }
    batch.ResizeB(0);
    while (pending.m_head) {
        void* mesh = pending.m_head->data;
        unsigned tri = ((CacheMesh*)mesh)->triCount * 3;
        unsigned nextCount = count2 + tri;
        if (nextCount < 65000) {
            count2 = nextCount;
            batch.Insert(batch.end(), mesh);
            pending.PopHeadC();
        } else {
            UploadIndices(count2, &batch);
            batch.ResizeB(0);
            count2 = 0;
        }
    }
    UploadIndices(count2, &batch);
    ((CacheInsertList*)&entries)->Reset();
}

// The linker folded this copy with the identical function of another class (2026-12-24, iteration 340).
typedef List<void*> CacheEntryList;
template<> void CacheEntryList::AddTail(void* item) // 0x4aecf0
{
    Node* node = m_free;
    if (!node) {
        node = (Node*)operator new(sizeof(Node));
        if (node) {
            node->prev = 0;
            node->next = 0;
            node->data = 0;
        } else {
            node = 0;
        }
    } else {
        m_free = node->next;
        m_freeCount--;
    }
    Node* tail = m_tail;
    node->data = item;
    node->prev = tail;
    node->next = 0;
    if (tail) {
        m_tail = node;
        tail->next = node;
        m_count++;
        return;
    }
    m_head = node;
    m_tail = node;
    m_count++;
}
void CacheInsertList::InsertAfter(Node* previous, void* mesh) // 0x4aed60
{
    Node* node = m_free;
    if (!node) {
        node = (Node*)operator new(sizeof(Node));
        if (node) {
            node->prev = 0;
            node->next = 0;
            node->data = 0;
        } else node = 0;
    } else {
        m_free = node->next;
        m_freeCount--;
    }
    node->data = mesh;
    node->prev = previous;
    node->next = previous->next;
    previous->next = node;
    if (node->next) {
        node->next->prev = node;
    } else {
        m_tail = node;
    }
    m_count++;
}
CachePendingList::~CachePendingList() {} // 0x49ad30
