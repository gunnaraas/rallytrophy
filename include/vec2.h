#ifndef VEC2_H
#define VEC2_H

// A 2D point. Arrays of it are built with the vector constructor iterator (the constructor is folded to 0x490ad0, the
// destructor to 0x402c90).

class Vec2 {
public:
    __forceinline Vec2() {}
    __forceinline ~Vec2() {}
    __forceinline Vec2(const Vec2& o) { x = o.x; y = o.y; }
    __forceinline Vec2(float px, float py) { x = px; y = py; }
    __forceinline Vec2 operator+(const Vec2& o) const // 0x476490
    {
        Vec2 r;
        r.x = o.x + x;
        r.y = o.y + y;
        return r;
    }
    __forceinline Vec2 operator-(const Vec2& o) const { return Vec2(x - o.x, y - o.y); } // 0x46fdf0
    __forceinline Vec2 operator*(float s) const { return Vec2(s * x, s * y); } // 0x46fe20
    __forceinline Vec2 operator/(float s) const { float t = 1.0f / s; return Vec2(t * x, t * y); } // 0x46fe50
    Vec2& operator*=(float k) { x *= k; y *= k; return *this; }
    float x;
    float y;
};

// Copies member by member; the implicit operator= of Vec2 copies both floats at once.
// History: analysis/history/headers.md
inline void CopyVector(Vec2& d, const Vec2& s) { d.x = s.x; d.y = s.y; }

#endif
