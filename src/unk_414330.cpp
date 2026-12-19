#include "unk_414330.h"
#include "scene_object.h"

struct Elem48 { Elem48(); ~Elem48(); char pad[0x48]; }; // dtor 0x402c90
struct Elem24 { Elem24(); ~Elem24(); char pad[0x24]; }; // dtor 0x402c90 (same shared helper)

struct Vec48 {
    int pad0;
    Elem48* first;
    Elem48* last;
    Elem48* end;
    void Clear(); // 0x4143e0
};
struct Vec24 {
    int pad0;
    Elem24* first;
    Elem24* last;
    Elem24* end;
    void Clear(); // 0x414420
};
struct DwordVec {
    int pad0;
    int* first;
    int* last;
    int Size(); // 0x414460
};
struct Holder6b0 {
    char pad[0x6b0];
    int* obj;
    int Func414360(); // 0x414360
};

// FUNCTION: RALLYTROPHY 0x414330
// SYMBOL: ??GScenePoint@@QBE?AU0@ABU0@@Z
// 2026-12-15 (iteration 223): ScenePoint is a typedef of Vec3; the symbol is now
// SYMBOL: ??GVec3@@QBE?AV0@ABV0@@Z
// ScenePoint::operator- (twin of operator+ at 0x419f00): the dead zero store is VC6's return-value flag for an
// object with a dtor.
// History: analysis/history/unk_414330.md
ScenePoint ScenePoint::operator-(const ScenePoint& other) const
{
    return ScenePoint(x - other.x, y - other.y, z - other.z);
}
// Callers that still use the POD view reach the same code.
#pragma comment(linker, "/alternatename:?Sub@S414Vec3@@QBEXPAMPBM@Z=??GVec3@@QBE?AV0@ABV0@@Z")

// FUNCTION: RALLYTROPHY 0x414360
int Holder6b0::Func414360()
{
    int r = 0;
    int* o = obj;
    if (o) {
        r = o[1];
    }
    return r;
}

// FUNCTION: RALLYTROPHY 0x414370
// 2026-12-19 (iteration 274): S414Sphere is the SceneSphere (previous lines `int S414Sphere::Contains(const float* p, float extra) const`,
// `float rr = extra + r;`, `*(int*)&c.y = *(int*)&y;`, `float dx = x - p[0];`, `*(int*)&c.z = *(int*)&z;`: commit 893319e).
int SceneSphere::Contains(const float* p, float extra) const
{
    float rr = extra + radius;
    struct V { int x; float y, z; } c;
    *(int*)&c.y = *(int*)&center.y;
    float rr2 = rr * rr;
    float dx = center.x - p[0];
    *(int*)&c.z = *(int*)&center.z;
    float dy = c.y - p[1];
    float dz = c.z - p[2];
    float d2 = dx * dx + dy * dy + dz * dz;
    // squared distance and radius compared as raw float bits (valid for non-negative floats)
    return *(int*)&d2 <= *(int*)&rr2;
}

// FUNCTION: RALLYTROPHY 0x4143e0
void Vec48::Clear()
{
    for (Elem48* p = first; p != last; ++p) {
        p->~Elem48();
    }
    operator delete(first);
    first = 0;
    last = 0;
    end = 0;
}

// FUNCTION: RALLYTROPHY 0x414420
void Vec24::Clear()
{
    for (Elem24* p = first; p != last; ++p) {
        p->~Elem24();
    }
    operator delete(first);
    first = 0;
    last = 0;
    end = 0;
}

// FUNCTION: RALLYTROPHY 0x414460
int DwordVec::Size()
{
    if (first == 0) {
        return 0;
    }
    return last - first;
}

// FUNCTION: RALLYTROPHY 0x414480
extern int DAT_004e1344;
int* __cdecl Func414480()
{
    return &DAT_004e1344;
}

struct S414Data { ~S414Data(); }; // dtor original: FUN_004a86d0

// FUNCTION: RALLYTROPHY 0x4144e0
void S414List::RemoveNode(S414Node* n)
{
    delete (S414Data*)n->data;
    if (n == head) {
        head = n->next;
    } else {
        n->prev->next = n->next;
    }
    if (n == tail) {
        tail = n->prev;
    } else {
        n->next->prev = n->prev;
    }
    int c = count;
    n->next = freeList;
    int f = freeCount;
    freeList = n;
    n->prev = 0;
    count = c + 1;
    freeCount = f - 1;
}

#pragma comment(linker, "/alternatename:?Grow@StMsg@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Tidy@StMsg@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?AssignCall@StMsg@@QAEAAV1@PBDI@Z=?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z")
#pragma comment(linker, "/alternatename:?MaxSize@StMsg@@QBEIXZ=?max_size@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIXZ")
#pragma comment(linker, "/alternatename:?Eos@StMsg@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
#pragma comment(linker, "/alternatename:?Copy@StMsg@@QAEXI@Z=?_Copy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")

// FUNCTION: RALLYTROPHY 0x414550
// SYMBOL: ?replace@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PAD0PBD1@Z
// string::replace(iterator, iterator, const char*, const char*)
typedef void Inst_414550();
// The address-of forces the out-of-line instance (a direct call is inlined).
typedef std::string& (std::string::*StringReplaceRange)(char*, char*, const char*, const char*);
StringReplaceRange g_stringReplaceRange_414550 = &std::string::replace;
