// Pooled hash multimap and early startup helpers (0x402d70-0x403250).
#include <windows.h>
#include "unk_402d70.h"

extern void* __cdecl PoolAlloc(unsigned int bytes); // 0x4c1276 (operator new)
extern int __cdecl FUN_004c0d01(void (__cdecl *callback)(void));
extern float DAT_005070d8, DAT_005070dc;

static inline unsigned int Hash(unsigned int k)
{
    unsigned int h = k >> 6;
    return (h + (h >> 16) + (h >> 8)) & 0xff;
}
#define HASH(k) Hash(k)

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
struct HashPoolVec {
    char alloc;
    HashNode** first;
    HashNode** last;
    HashNode** end;
    unsigned int Size() const { return first == 0 ? 0 : (unsigned int)(last - first); }
    HashNode** Ucopy(HashNode** f, HashNode** l, HashNode** d); // 0x424320
    void Ufill(HashNode** d, unsigned int n, HashNode* const& x); // 0x424350
    void Destroy(HashNode** f, HashNode** l); // 0x403130
    static void ConstructPtr(HashNode** p, HashNode* const& v); // 0x403140
    void Insert(HashNode** P, unsigned int M, HashNode* const& X)
    {
        if ((unsigned int)(end - last) < M) {
            unsigned int N = Size() + (M < Size() ? Size() : M);
            int An = (int)N;
            if (An < 0)
                An = 0;
            HashNode** S = (HashNode**)operator new(An * sizeof(HashNode*));
            HashNode** Q = S;
            for (HashNode** F = first; F != P; ++Q, ++F)
                ConstructPtr(Q, *F);
            Ufill(Q, M, X);
            Ucopy(P, last, Q + M);
            Destroy(first, last);
            operator delete(first);
            end = S + N;
            last = S + Size() + M;
            first = S;
        } else if ((unsigned int)(last - P) < M) {
            Ucopy(P, last, P + M);
            Ufill(last, M - (last - P), X);
            for (HashNode** F = P; F != last; ++F)
                *F = X;
            last += M;
        } else if (0 < M) {
            Ucopy(last - M, last, last);
            std::copy_backward(P, last - M, last);
            std::fill(P, P + M, X);
            last += M;
        }
    }
};

// FUNCTION: RALLYTROPHY 0x402f30
void HashMap::Grow()
{
    HashNode* blk = (HashNode*)PoolAlloc(0x4000);
    HashPoolVec* v = (HashPoolVec*)&pool;
    v->Insert(v->last, 1, blk);
    LinkBlock(blk);
}

// FUNCTION: RALLYTROPHY 0x403130
void __stdcall Noop403130(int, int)
{
}

// VC6 std::_Construct helper for pointer elements: copy one pointer when the destination is non-null.
// FUNCTION: RALLYTROPHY 0x403140
void __cdecl FUN_00403140(void** dest, void* const* value)
{
    if (dest) {
        *dest = *value;
    }
}

// FUNCTION: RALLYTROPHY 0x403190
Zeroed403190::Zeroed403190()
{
    a = 0;
    for (int i = 0; i < 8; i++) {
        b[i] = 0;
        for (int j = 0; j < 13; j++)
            d[i][j] = 0;
    }
    for (int j = 0; j < 13; j++)
        c[j] = 0;
}

// FUNCTION: RALLYTROPHY 0x4031e0
void __stdcall Noop4031e0(int, int, int)
{
}

// FUNCTION: RALLYTROPHY 0x403230
void InitDat5070d8()
{
    DAT_005070d8 = 32.0f;
    DAT_005070dc = 600.0f;
}

void __cdecl Noop403260();
// FUNCTION: RALLYTROPHY 0x403250
void Register403260()
{
    FUN_004c0d01(Noop403260);
}
