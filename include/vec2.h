#ifndef VEC2_H
#define VEC2_H

// A 2D point with empty out-of-line constructor/destructor (arrays of it
// go through the EH vector constructor iterator; ctor folds to 0x490ad0,
// dtor to 0x402c90).

class Vec2 {
public:
    Vec2() {}
    ~Vec2() {}
    // Free in the inliner's budget: as a plain inline function (45 nodes, charged from 41) the menu loaders and the BuildRects functions
    // have fewer nodes than the original's inline choices need (23 functions in 17 files). `{ *this = o; }` stores y first.
    __forceinline Vec2(const Vec2& o) { x = o.x; y = o.y; }
    Vec2(float px, float py) { x = px; y = py; }
    Vec2 operator+(const Vec2& o) const // 0x476490
    {
        Vec2 r;
        r.x = o.x + x;
        r.y = o.y + y;
        return r;
    }
    Vec2 operator-(const Vec2& o) const { return Vec2(x - o.x, y - o.y); } // 0x46fdf0
    Vec2 operator*(float s) const { return Vec2(s * x, s * y); } // 0x46fe20
    Vec2 operator/(float s) const { float t = 1.0f / s; return Vec2(t * x, t * y); } // 0x46fe50
    Vec2& operator*=(float k) { x *= k; y *= k; return *this; }
    float x;
    float y;
};

// Member by member copy; the class has no operator= of its own (the implicit one copies both floats at once).
// LEAD (2026-12-28): as `__forceinline Vec2& operator=(const Vec2& o)` it serves every caller of CopyVector and LobbyScreen::Draw stays exact; SlotMenu::Frame
// then has 1 byte left (`[edi+eax]` of a string's end) and Stage::LoadConfig 6. As a plain inline member it is not expanded in Stage::LoadConfig.
inline void CopyVector(Vec2& d, const Vec2& s) { d.x = s.x; d.y = s.y; }

#endif
