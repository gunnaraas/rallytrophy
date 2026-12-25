#ifndef HASH_MAP_H
#define HASH_MAP_H
// Formerly include/unk_402d70.h.
#include <vector>
// Pooled 256-bucket hash multimap 0x402d70-0x402f30: key = address-like uint, value = int.
struct HashNode {            // 16 bytes
    HashNode* next;          // 0x0 bucket chain (distinct keys)
    HashNode* dup;           // 0x4 chain of equal keys
    unsigned int key;        // 0x8
    int val;                 // 0xc
};
struct HashMap {
    int hits;                // 0x0 (bumped by Find on a hit)
    int count;               // 0x4
    HashNode* bucket[256];   // 0x8
    HashNode* freelist;      // 0x408
    std::vector<HashNode*> pool; // 0x40c (allocator) / 0x410..0x418; blocks of 0x400 nodes
    HashMap();                           // 0x402ca0
    ~HashMap();                          // 0x402d00
    void Init();                         // 0x402d70
    void Insert(unsigned int key, int val); // 0x402da0
    int Find(unsigned int key, int val);    // 0x402e40
    void Reset();                        // 0x402eb0
    void LinkBlock(HashNode* b);         // 0x402ef0
    void Grow();                         // 0x402f30
};
// Zeroed 0x1f8-byte table (global at 0x56aeb0, ctor 0x403190, empty out-of-line dtor 0x48e660).
// 2026-12-19 (iteration 275): Zeroed403190 is the debug overlay of RaceSession::RaceLoop 0x493650 (the DebugOverlay view of
// src/unk_491fb0.cpp): the race loop calls 0x48e660, 0x4031e0 (with the race's text renderer) and 0x48e660 again with
// `mov ecx, 0x56aeb0`, so both are thiscall members of this object, empty in this build; 0x4031e0 follows the constructor in
// its TU (src/unk_403190.cpp). Old text:
#if 0
struct Zeroed403190 {
    int a;
    int b[8];
    int c[13];
    int d[8][13];
    Zeroed403190();                      // 0x403190
    ~Zeroed403190();                     // 0x48e660 (empty, folded)
};
#endif
class WrappedGlyphFont;
struct DebugOverlay {
    int a;
    int b[8];
    int c[13];
    int d[8][13];
    DebugOverlay();                      // 0x403190
    ~DebugOverlay();                     // 0x48e660 (empty, folded)
    void EmptyStub();                 // 0x48e660 (empty, folded): called before and after the text pass
    void DrawDebugText(WrappedGlyphFont* text, int a, int b); // 0x4031e0 (empty, ret 0xc): the text pass
};
#endif
