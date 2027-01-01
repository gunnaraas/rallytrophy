#ifndef HASH_MAP_H
#define HASH_MAP_H
#include <vector>
// A pooled hash multimap with 256 buckets. The key is an address-like unsigned int, the value an int.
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
// A zeroed 0x1f8-byte table, global at 0x56aeb0: the debug overlay of RaceSession::RaceLoop 0x493650. Its calls are
// empty in this build.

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
