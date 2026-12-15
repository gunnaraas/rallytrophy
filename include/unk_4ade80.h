#ifndef UNK_4ADE80_H
#define UNK_4ADE80_H
#include "unk_45e480.h"
#include "unk_401cf0.h"
class CacheMeshList : public MSMeshes {
public:
    int Count(); // 0x4a6840
};
// Material fields the cache reads when grouping meshes.
struct CacheMaterial {
    int unk00;
    int textured;                // 0x04: non-zero sets bit 1 of the group key
    BYTE unk08[0x9c - 8];
    unsigned renderFlags;        // 0x9c: bits 0x180 set bit 0 of the group key
};
// Typed view of a ModelObject as the cache reads it.
struct CacheModelView {
    int unk00;
    int state;                   // 0x04: 1 = preload its meshes
    BYTE unk08[0x124 - 8];
    CacheMeshList meshes;  // 0x124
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
// Typed view of CarModelCache's opaque storage; same 0x3c-byte layout.
class ModelCacheState {
public:
    int grouped;
    RenderDevice* device;
    List<void*> entries;
    std::vector<void*> vertices;
    std::vector<void*> indices;
    ~ModelCacheState();
    void Clear();
    void Preload(std::vector<ModelObject*> objects);
    void Release(ModelObject* object);
    void Add(void* mesh);
    void Reload(RenderDevice* renderer);
    void BuildVertices(unsigned count, unsigned char flags, std::vector<void*>* meshes);
    void BuildIndices(unsigned count, std::vector<void*>* meshes);
};
class CacheInsertList : public List<void*> {
public:
    void InsertAfter(Node* previous, void* mesh); // 0x4aed60
    void Reset(); // 0x4aecb0
};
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
class CacheBufferDevice {
public:
    virtual void slot0();
    virtual void slot1();
    virtual void slot2();
    virtual void slot3();
    virtual void slot4();
    virtual void slot5();
    virtual void slot6();
    virtual void slot7();
    virtual void slot8();
    virtual void slot9();
    virtual void slot10();
    virtual void slot11();
    virtual void slot12();
    virtual void slot13();
    virtual void slot14();
    virtual void slot15();
    virtual void slot16();
    virtual void slot17();
    virtual void slot18();
    virtual void slot19();
    virtual void slot20();
    virtual void slot21();
    virtual void slot22();
    virtual void slot23();
    virtual void slot24();
    virtual void slot25();
    virtual void slot26();
    virtual void slot27();
    virtual void slot28();
    virtual void slot29();
    virtual void slot30();
    virtual void slot31();
    virtual void slot32();
    virtual void slot33();
    virtual void slot34();
    virtual void slot35();
    virtual void slot36();
    virtual void slot37();
    virtual void slot38();
    virtual void slot39();
    virtual void slot40();
    virtual void slot41();
    virtual void slot42();
    virtual void slot43();
    virtual void slot44();
    virtual void slot45();
    virtual void slot46();
    virtual void slot47();
    virtual void slot48();
    virtual void slot49();
    virtual void slot50();
    virtual void slot51();
    virtual void slot52();
    virtual void slot53();
    virtual void slot54();
    virtual void slot55();
    virtual void slot56();
    virtual void slot57();
    virtual void slot58();
    virtual void slot59();
    virtual void slot60();
    virtual void slot61();
    virtual void slot62();
    virtual void slot63();
    virtual void slot64();
    virtual void slot65();
    virtual void slot66();
    virtual void slot67();
    virtual void slot68();
    virtual void slot69();
    virtual void slot70();
    virtual void slot71();
    virtual void ReleaseVertices(void* buffer);
    virtual void slot73();
    virtual void ReleaseIndices(void* buffer);
};
#endif
