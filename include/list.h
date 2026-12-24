#ifndef LIST_H
#define LIST_H
// Doubly linked list (not STL) with a free list of recycled nodes (0x14 bytes): the one list template of the program.
// 2026-12-24 (iteration 343): one template for List (include/rallytrophy.h), CarList (include/car_list.h), ObjectList (include/sound.h),
// SpriteList (include/unk_414330.h), CacheInsertList / CachePendingList (include/model_cache.h, include/unk_4ade80.h) and TextureInsertList
// (include/unk_4aed60.h). Every member is defined in the class; VC6 decides per call whether it is expanded, which is what the copies told
// apart. The linker folded the copies for the pointer types. Previous lines: commit 8124cf5a.
template <class T>
class List {
public:
    struct Node {
        Node() { next = prev = 0; data = 0; }
        ~Node() {}
        Node* Next() const { return next; } // 0x464990
        T Data() const { return data; }     // 0x4649a0
        // fakematch: 2026-12-24 (iteration 343): Next, Data and AddTail as calls, for the last loop of Car::Car (defined in src/unk_45e480.cpp). The
        // original constructor is past VC6's limit of 35000 inline nodes there; ours, with its string stand-ins, has 28265.
        Node* NextCall() const;
        T DataCall() const;
        Node* next; // 0x0
        Node* prev; // 0x4
        T data;     // 0x8
    };

    List()
    {
        m_head = m_tail = m_free = 0;
        m_count = 0;
        m_freeCount = 0;
    }

    // 0x49ad30
    ~List()
    {
#ifdef LIST_DESTRUCTOR_KEEPS_NEXT
        // fakematch: 2026-12-24 (iteration 343): the same loop with the next node in a local; ~Car 0x461a40 is exact only with it (else 2285 of 2276
        // bytes, 373 differ), ~List 0x49ad30, ~ModelCacheState and ~RenderPluginLoader only without. Ten common spellings tried.
        Node* head = m_head;
        while (head) {
            Node* next = head->next;
            m_head = next;
            if (head == m_tail) {
                m_tail = head->prev;
            } else {
                next->prev = head->prev;
            }
            head->next = m_free;
            head->prev = 0;
            m_free = head;
            m_freeCount++;
            m_count--;
            head = next;
        }
#else
        while (m_head) {
            Remove(m_head);
        }
#endif
        Node* node = m_free;
        while (node) {
            Node* next = node->next;
            delete node;
            node = next;
        }
        m_free = 0;
    }

    Node* Head() const { return m_head; } // 0x464990 (folded with Node::Next)
    int Count() const { return m_count; }

    // Appends in a recycled node, or a new one. 0x4aecf0
    void AddTail(T item)
    {
        Node* node;
        if (!m_free) {
            node = new Node;
        } else {
            node = m_free;
            Node* next = node->next;
            m_free = next;
            m_freeCount -= 1;
        }
        node->data = item;
        node->prev = m_tail;
        node->next = 0;
        if (m_tail) {
            m_tail->next = node;
        } else {
            m_head = node;
        }
        m_tail = node;
        m_count++;
    }

    void AddTailCall(T item); // see Node::NextCall

    // Appends every item of `other`.
    void AddTail(const List& other)
    {
        for (Node* node = other.Head(); node != 0; node = node->Next()) {
            T item = node->Data();
            AddTail(item);
        }
    }

    // Links a node after `previous` (never null). 0x4aed60
    void InsertAfter(Node* previous, T item)
    {
        Node* node = m_free;
        if (!node) {
            node = new Node;
        } else {
            m_free = node->next;
            m_freeCount--;
        }
        node->data = item;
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

    Node* Find(T item)
    {
        for (Node* node = m_head; node; node = node->next) {
            if (node->data == item) {
                return node;
            }
        }
        return 0;
    }

    // Unlinks the first node. The locals are the reload pattern of ModelCacheState::Reload.
    T RemoveHead()
    {
        Node* node = m_head;
        T item = node->data;
        Node* next = node->next;
        m_head = next;
        if (node == m_tail) {
            Node* prev = node->prev;
            m_tail = prev;
        } else {
            Node* prev = node->prev;
            Node* after = node->next;
            after->prev = prev;
        }
        node->next = m_free;
        node->prev = 0;
        m_free = node;
        m_freeCount++;
        m_count--;
        return item;
    }

    // Unlinks a node and recycles it on the free list. 0x414490
    void Remove(Node* node)
    {
        if (node == m_head) {
            m_head = node->next;
        } else {
            node->prev->next = node->next;
        }
        if (node == m_tail) {
            m_tail = node->prev;
        } else {
            node->next->prev = node->prev;
        }
        node->next = m_free;
        node->prev = 0;
        m_free = node;
        m_freeCount++;
        m_count--;
    }

    // Removes the first node that holds the item.
    void RemoveItem(T item)
    {
        Node* node = Find(item);
        if (node) {
            Remove(node);
        }
    }

    // Deletes the item with its node. 0x4144e0
    void DeleteNode(Node* node)
    {
        if (node->data) {
            delete node->data;
        }
        Remove(node);
    }

    // 0x4aecb0
    void RemoveAll()
    {
        Node* node = Head();
        while (node) {
            Remove(node);
            node = Head();
        }
    }

    void DeleteAll()
    {
        Node* node = Head();
        while (node) {
            DeleteNode(node);
            node = Head();
        }
    }

    Node* m_head;    // 0x0
    Node* m_tail;    // 0x4
    Node* m_free;    // 0x8
    int m_count;     // 0xc
    int m_freeCount; // 0x10
};
#endif
