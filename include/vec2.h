#ifndef VEC2_H
#define VEC2_H

// A 2D point with empty out-of-line constructor/destructor (arrays of it
// go through the EH vector constructor iterator; ctor folds to 0x490ad0,
// dtor to 0x402c90).

class Vec2 {
public:
    Vec2() {}
    ~Vec2() {}
    Vec2(const Vec2& o) { x = o.x; y = o.y; }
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
    float x;
    float y;
};

#endif
