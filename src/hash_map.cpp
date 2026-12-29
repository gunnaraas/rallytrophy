// Pooled hash multimap (0x402ca0..0x403140) and its std::_Destroy / _Construct instances (0x403130 / 0x403140).
// One original TU; the ctype<wchar_t>::id initialiser pair 0x403160 ends it.
#include <string>
#include <windows.h>
#include "hash_map.h"

void* __cdecl operator new(unsigned int bytes);

static inline unsigned int Hash(unsigned int k)
{
    unsigned int h = k >> 6;
    return (h + (h >> 16) + (h >> 8)) & 0xff;
}
#define HASH(k) Hash(k)

// 0x402c90 is no function of this unit but the last body of src/mesh_set.cpp.

// FUNCTION: RALLYTROPHY 0x402ca0
HashMap::HashMap()
{
    Init();
    Grow();
}

// FUNCTION: RALLYTROPHY 0x402d00
HashMap::~HashMap()
{
    for (unsigned int i = 0; i < pool.size(); i++)
        operator delete(pool[i]);
}

// Empties the map: clears the buckets and puts all nodes back on the free list. CarBody::Collide and CarBody::CollideWith call it before each test.
// FUNCTION: RALLYTROPHY 0x402d70
void HashMap::Init()
{
    count = 0;
    hits = 0;
    for (int i = 0; i < 256; i++)
        bucket[i] = 0;
    freelist = 0;
    Reset();
}

// Adds (key, val): a new key heads its bucket chain, an equal key joins the dup chain of its first node.
// FUNCTION: RALLYTROPHY 0x402da0
void HashMap::Insert(unsigned int key, int val)
{
    count++;
    unsigned int h = HASH(key);
    if (freelist == 0)
        Grow();
    HashNode* node = freelist;
    freelist = node->next;
    HashNode* found = bucket[h];
    HashNode* head = bucket[h];
    while (found != 0 && found->key != key)
        found = found->next;
    if (found != 0) {
        node->dup = found->dup;
        found->dup = node;
        node->key = key;
        node->next = 0;
        node->val = val;
    } else {
        bucket[h] = node;
        node->next = head;
        node->key = key;
        node->dup = 0;
        node->val = val;
    }
}

// 1 if the pair (key, val) is stored. hits counts the successful calls.
// FUNCTION: RALLYTROPHY 0x402e40
int HashMap::Find(unsigned int key, int val)
{
    hits++;
    for (HashNode* p = bucket[HASH(key)]; p != 0; p = p->next) {
        if (p->key == key) {
            for (; p != 0; p = p->dup)
                if (p->val == val)
                    return 1;
            break;
        }
    }
    hits--;
    return 0;
}

// Puts the nodes of every block back on the free list; the buckets and the count are not cleared.
// FUNCTION: RALLYTROPHY 0x402eb0
void HashMap::Reset()
{
    for (unsigned int i = 0; i < pool.size(); i++)
        LinkBlock(pool[i]);
}

// Links the 0x400 nodes of a block in address order and puts them in front of the free list.
// FUNCTION: RALLYTROPHY 0x402ef0
void HashMap::LinkBlock(HashNode* p)
{
    HashNode* b = p;
    int n = 0x3ff;
    do {
        n--;
        p->dup = 0;
        p->next = p + 1;
        p++;
    } while (n != 0);
    HashNode* old = freelist;
    freelist = b;
    p->next = old;
    p->dup = 0;
}

// Adds a block of 0x400 nodes (0x4000 bytes) to the pool and to the free list.

// FUNCTION: RALLYTROPHY 0x402f30
void HashMap::Grow()
{
    HashNode* blk = (HashNode*)operator new(0x4000);
    pool.push_back(blk);
    LinkBlock(blk);
}

// FUNCTION: RALLYTROPHY 0x403130
// SYMBOL: ?_Destroy@?$vector@PAUHashNode@@V?$allocator@PAUHashNode@@@std@@@std@@IAEXPAPAUHashNode@@0@Z
// This and the next are std::vector<HashNode*>'s own helpers, called by insert in Grow.

// VC6 std::_Construct helper for pointer elements: copy one pointer when the destination is non-null.
// FUNCTION: RALLYTROPHY 0x403140
// SYMBOL: ?_Construct@std@@YAXPAPAUHashNode@@ABQAU2@@Z

