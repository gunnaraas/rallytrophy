#ifndef CAR_LIST_H
#define CAR_LIST_H
// 2026-12-16 (iteration 246): CarList moved here from include/unk_45e480.h so that the model loader (include/unk_4af950.h: ModelFile's material
// list, filled with `new Sprite` by ReadMaterial) and the Car (its three material lists) share it. It is its own template, not List<T> of
// rallytrophy.h: its destructor keeps the next node in a register where List's RemoveAll reloads m_head (analysis/NOTES.md iteration 245).
// Intrusive doubly linked list with a free list (the same layout and out-of-line AddTail 0x4aecf0 /
// RemoveNode 0x414490 as List<T> in rallytrophy.h; dtor shape differs slightly: see ~CarObject).
template <class T>
class CarList {
public:
    struct Node {
        Node() { prev = 0; next = 0; data = 0; }
        ~Node() {}
        Node* Next();  // 0x464990 (out of line: the constructor calls it)
        T Data();      // 0x4649a0
        Node* next; // 0x0
        Node* prev; // 0x4
        T data;     // 0x8
    };
    CarList()
    {
        m_head = m_tail = m_free = 0;
        m_count = 0;
        m_freeCount = 0;
    }
    ~CarList()
    {
        Node* head = m_head;
        while (head) {
            Node* node = head;
            Node* next = node->next;
            m_head = next;
            if (node == m_tail) {
                m_tail = node->prev;
            } else {
                next->prev = node->prev;
            }
            node->next = m_free;
            node->prev = 0;
            m_free = node;
            m_freeCount++;
            m_count--;
            head = next;
        }
        Node* node = m_free;
        while (node) {
            Node* next = node->next;
            delete node;
            node = next;
        }
        m_free = 0;
    }
    void AddTail(T item);              // 0x4aecf0 (out of line)
    void RemoveNode(Node* node);       // 0x414490 (out of line)
    Node* m_head;    // 0x0
    Node* m_tail;    // 0x4
    Node* m_free;    // 0x8
    int m_count;     // 0xc
    int m_freeCount; // 0x10
};

#endif
