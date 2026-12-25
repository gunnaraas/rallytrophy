// 2026-12-14 (TU audit part 2): merged translation unit (0x402c90..0x404d20): former unk_404ba0.cpp + unk_402d70.cpp +
// unk_403270.cpp. Evidence: unk_404ba0.cpp's pieces surround the other two in address order (HashMap ctor/dtor 0x402c90..0x402d00
// before HashMap::Init, the string::assign instance and the language-array stubs 0x404c80..0x404d20 after ReplayFiles::Load), and
// the scale pair DAT_005070d8/dc (a global with a constructor, set to 32.0f/600.0f by the _$E block at 0x403230)
// Formerly src/unk_402c90.cpp.
// is read only by LoadScreen::Draw 0x403890 inside the range. The two language arrays are now real std::string arrays (the
// Elem16A/Elem16B stand-ins collided with rallytrophy.h's declarations once unk_403270's includes joined; the stubs match
// with the real type); the _$E<n> SYMBOL numbers were renumbered to the merged counter. Not merged (tested): language.cpp
// (reads the arrays; FUN_00404d50 goes 822 bytes exact -> 70 differing when the arrays are defined in its TU; the reader state
// objects 0x507e7c/80/84, 0x508284/88/8c are shared with config.cpp, which is a separate, larger merge). Measured: 46/46 as before
// (with language.cpp), ReplayHeader::Load 1117 bytes / 27 differing before and after; reloccheck 0 definite.
// 2026-12-14 (TU split, iteration 172): the ctype<wchar_t>::id initialiser pairs inside this file (0x403160, 0x4031f0, 0x403c60, 0x404c40; tools/tu/boundary_map.py) show it held
// 2026-12-14 (TU split, iteration 172): five original TUs, so it is split again at them. This file is the first TU (0x402c90..0x403140, pair 0x403160): HashMap and its
// 2026-12-14 (TU split, iteration 172): pointer std::_Destroy/_Construct instances 0x403130/0x403140 (COMDAT template helpers, placed with their user).
// Early startup helpers: std::string::assign(const char*, n), static array init stubs, HashMap ctor.
// Pooled hash multimap and early startup helpers (0x402d70-0x403250).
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

// 2026-12-24 (iteration 348): 0x402c90 is no function of this unit but the last body of src/mesh_set.cpp. Previous lines: commit 136fa465.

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

// FUNCTION: RALLYTROPHY 0x402eb0
void HashMap::Reset()
{
    for (unsigned int i = 0; i < pool.size(); i++)
        LinkBlock(pool[i]);
}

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

// VC6's vector layout and insert(count, value) body, copied from the local VC6 vector header's algorithm.
// The target expands this call in HashMap::Grow while retaining the allocator helpers as calls.
// 2026-12-24 (iteration 336): HashPoolVec was the std::vector<HashNode*>. Previous lines: commit f36ec135.

// FUNCTION: RALLYTROPHY 0x402f30
void HashMap::Grow()
{
    HashNode* blk = (HashNode*)operator new(0x4000);
    pool.push_back(blk);
    LinkBlock(blk);
}

// FUNCTION: RALLYTROPHY 0x403130
// SYMBOL: ?_Destroy@?$vector@PAUHashNode@@V?$allocator@PAUHashNode@@@std@@@std@@IAEXPAPAUHashNode@@0@Z
// 2026-12-24 (iteration 343): this and the next are std::vector<HashNode*>'s own helpers, called by insert in Grow; were Noop403130 and ConstructPointer. Previous lines:
// commit 34835ac4.

// VC6 std::_Construct helper for pointer elements: copy one pointer when the destination is non-null.
// FUNCTION: RALLYTROPHY 0x403140
// SYMBOL: ?_Construct@std@@YAXPAPAUHashNode@@ABQAU2@@Z

