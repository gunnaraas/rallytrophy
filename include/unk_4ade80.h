#ifndef UNK_4ADE80_H
#define UNK_4ADE80_H
#include "unk_45e480.h"
#include "unk_401cf0.h"
// 2026-12-24 (iteration 336): CacheMeshList / CacheModelView were the ModelObject and its MeshList. Previous lines: commit f36ec135.
#include "model_object.h"
#include "model_triangle_cache.h"
// Material fields the cache reads when grouping meshes.
struct CacheMaterial {
    int unk00;
    int textured;                // 0x04: non-zero sets bit 1 of the group key
    BYTE unk08[0x9c - 8];
    unsigned renderFlags;        // 0x9c: bits 0x180 set bit 0 of the group key
};
// Typed view of one mesh entry held by the cache (an MSSub).
struct CacheMesh {
    CacheMaterial* material;     // 0x00
    int vertices, indices;  // 0x04, 0x08: as Mesh (unk_474c50.h), unread here
    unsigned short vertexCount;  // 0x0c
    unsigned short triCount;     // 0x0e
    int unk10, unk14, unk18;
    unsigned flags;              // 0x1c
};
// 2026-12-15 (iteration 239): ModelCacheState moved to include/model_cache.h (with its comment line).
#include "model_cache.h"
class CacheBatch : public std::vector<void*> {
public:
    ~CacheBatch(); // 0x401bb0
    void Insert(iterator where, void* const& mesh); // 0x4293c0
    unsigned int Size() const;                      // 0x414460
    iterator Erase(iterator first, iterator last);  // 0x484380
    void ResizeB(unsigned int n, void* const& x = (void*)0)
    {
        if (Size() < n) {
            insert(end(), n - Size(), x);
        } else if (n < Size()) {
            Erase(begin() + n, end());
        }
    }
    void Resize(unsigned int n, void* const& x = (void*)0)
    {
        if (n && Size() < n) {
            insert(end(), n - Size(), x);
        } else if (n < Size()) {
            Erase(begin() + n, end());
        }
    }
};
class CachePendingList : public List<void*> {
public:
    ~CachePendingList(); // 0x49ad30: destroys active and recycled nodes
    void PopHead()
    {
        Node* node = m_head; m_head = node->next; Node* prev = node->prev;
        if (node == m_tail) { m_tail = prev; } else { node->next->prev = prev; }
        node->next = m_free;
        node->prev = 0;
        m_free = node;
        m_freeCount++;
        m_count--;
    }
    // Same as PopHead; reading prev inside each arm keeps the m_head store before the m_tail cmp (Reload phase 1).
    void PopHeadB()
    {
        Node* node = m_head;
        m_head = node->next;
        if (node == m_tail) { Node* p = node->prev; m_tail = p; } else { Node* p = node->prev; node->next->prev = p; }
        node->next = m_free;
        node->prev = 0;
        m_free = node;
        m_freeCount++;
        m_count--;
    }
    // Phase 2 twin: next is read once into a local and stored to m_head before the tail test; prev is read per arm
    // and the else arm re-reads next into a local.
    void PopHeadC()
    {
        Node* node = m_head;
        Node* nx = node->next;
        m_head = nx;
        if (node == m_tail) { Node* p = node->prev; m_tail = p; } else { Node* p = node->prev; Node* q = node->next; q->prev = p; }
        node->next = m_free;
        node->prev = 0;
        m_free = node;
        m_freeCount++;
        m_count--;
    }
};
// 2026-12-24 (iteration 341): CacheBufferDevice was the RenderDevice (include/rallytrophy.h). Previous lines: commit 14e29c31.
#endif
