#pragma once
// S7 group 0x414330: small vector/sphere helpers.
// 2026-12-24 (iteration 336): S414Vec3 (unused) was the Vec3. Previous lines: commit f36ec135.
// 2026-12-19 (iteration 274): S414Sphere is the SceneSphere (include/scene_object.h; Contains 0x414370 is SceneSphere::Contains(const
// float*, float)): the callers of Stage::CollectNearPoint / CollectInSphere passed their SceneSphere through `(S414Sphere*)` casts. Old text:
#if 0
struct S414Sphere {
    float x, y, z, r;
    int Contains(const float* p, float extra) const; // 0x414370
};
#endif
// 2026-12-24 (iteration 340): S414Node / S414List (the two counts swapped) were the SpriteList (moved here from include/stage.h). Previous lines: commit a8c87605.
class Sprite;
// The Stage's sprite lists (ObjectList of include/sound.h with the members only the Stage uses).
struct SpriteList {
    struct Node {
        ~Node() {}
        Node* next;
        Node* prev;
        Sprite* data;
    };
    SpriteList()
    {
        m_head = m_tail = m_free = 0;
        m_count = 0;
        m_freeCount = 0;
    }
    ~SpriteList()
    {
        while (m_head)
            RemoveNode(m_head);
        Node* node = m_free;
        while (node) {
            Node* next = node->next;
            delete node;
            node = next;
        }
        m_free = 0;
    }
    void DeleteAll()
    {
        while (m_head)
            RemoveNodeDelete(m_head);
    }
    void RemoveNode(Node* node);       // 0x414490
    void RemoveNodeDelete(Node* node); // 0x4144e0: deletes the sprite with its node
    Node* m_head;
    Node* m_tail;
    Node* m_free;
    int m_count;
    int m_freeCount;
};
#include <string>
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct StMsg {
    StMsg(const std::allocator<char>& a = std::allocator<char>()) : alloc(a) { ptr = 0; len = 0; res = 0; }
    // basic_string(first, last): the iterator-range constructor (assign(first, last) = replace(begin(), end(), ...))
    StMsg(const char* first, const char* last, const std::allocator<char>& a = std::allocator<char>()) : alloc(a)
    {
        ptr = 0; len = 0; res = 0;
        Format(begin(), end(), first, last);
    }
    ~StMsg();
    void Freeze();
    char* begin() { Freeze(); return ptr; }
    char* end() { Freeze(); return ptr == 0 ? 0 : ptr + len; }
    bool Grow(unsigned int n, bool trim);
    void Tidy(bool built);
    StMsg& AssignCall(const char* text, unsigned int n);
    unsigned int MaxSize() const;
    void Copy(unsigned int n);
    void Eos(unsigned int n);
    StMsg& Format(char* first, char* last, const char* fmt, const char* arg);
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};
