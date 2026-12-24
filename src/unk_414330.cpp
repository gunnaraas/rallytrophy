#include "stage.h"
#include "unk_474c50.h"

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

// 2026-12-24 (iteration 343): 0x4143e0, 0x414420 and 0x414460 are vector members emitted by unk_40c790.cpp (their markers are there). Previous lines: commit 34835ac4.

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


// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).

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
