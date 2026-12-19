#pragma once
// S7 group 0x414330: small vector/sphere helpers.
struct S414Vec3 {
    float x, y, z;
    void Sub(float* out, const float* other) const; // 0x414330 = ScenePoint::operator- (alias in unk_414330.cpp)
};
// 2026-12-19 (iteration 274): S414Sphere is the SceneSphere (include/scene_object.h; Contains 0x414370 is SceneSphere::Contains(const
// float*, float)): the callers of Stage::CollectNearPoint / CollectInSphere passed their SceneSphere through `(S414Sphere*)` casts. Old text:
#if 0
struct S414Sphere {
    float x, y, z, r;
    int Contains(const float* p, float extra) const; // 0x414370
};
#endif
struct S414Node {
    S414Node* next;
    S414Node* prev;
    void* data;
};
struct S414List {
    S414Node* head;
    S414Node* tail;
    S414Node* freeList;
    int freeCount;
    int count;
    void RemoveNode(S414Node* n); // 0x4144e0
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
