#include "stage.h"
#include "unk_474c50.h"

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
// 2026-12-24 (iteration 340): Holder6b0 was the Stage (obj6b0, its weather effect). Previous lines: commit a8c87605.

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

// FUNCTION: RALLYTROPHY 0x414360
Sprite* Stage::WeatherMaterial()
{
    Sprite* material = 0;
    WeatherEffect* weather = obj6b0;
    if (weather) {
        material = weather->material;
    }
    return material;
}

// FUNCTION: RALLYTROPHY 0x414370
// 2026-12-24 (iteration 341): the centre is copied as a Vec3 (was two dword copies into a local struct). Previous lines: commit a8c87605.
// 2026-12-19 (iteration 274): S414Sphere is the SceneSphere (previous lines `int S414Sphere::Contains(const float* p, float extra) const`,
// `float rr = extra + r;`, `*(int*)&c.y = *(int*)&y;`, `float dx = x - p[0];`, `*(int*)&c.z = *(int*)&z;`: commit 893319e).
int SceneSphere::Contains(const float* p, float extra) const
{
    float rr = extra + radius;
    float rr2 = rr * rr;
    Vec3 d(center);
    d -= *(const Vec3*)p;
    float d2 = d.x * d.x + d.y * d.y + d.z * d.z;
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
// 2026-12-24 (iteration 343): std::string::_Nullstr(); its static is the zero byte at 0x4e1344.
const char* __cdecl StringNullstr()
{
    static const char c = 0;
    return &c;
}

// FUNCTION: RALLYTROPHY 0x4144e0
void SpriteList::RemoveNodeDelete(Node* node)
{
    delete node->data;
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

#pragma comment(linker, "/alternatename:?Grow@StMsg@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Tidy@StMsg@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?AssignCall@StMsg@@QAEAAV1@PBDI@Z=?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z")
#pragma comment(linker, "/alternatename:?MaxSize@StMsg@@QBEIXZ=?max_size@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIXZ")
#pragma comment(linker, "/alternatename:?Eos@StMsg@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
#pragma comment(linker, "/alternatename:?Copy@StMsg@@QAEXI@Z=?_Copy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
Elem48::~Elem48() {}
Elem24::~Elem24() {}

// The linker folded this copy with the identical function of another class (2026-12-24, iteration 340).
void SpriteList::RemoveNode(Node* node) // 0x414490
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
