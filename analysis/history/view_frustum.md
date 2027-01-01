# Attempt history: src/view_frustum.cpp

Moved from the source on 2026-12-25 (iteration 361); an unused helper, no caller left.

```cpp
static inline float PlaneDot(float a, float b, float c, const float* p)
{
    return a * p[-1] + c * p[1] + b * p[0];
}
```

Moved from the source on 2026-12-25 (iteration 361); an unused local removed (same bytes):

```cpp
        FrustumPlane* P = &planes[i]; FrustumPlane* T = &worldPlanes[i];
```

## 2026-12-28 (fakematch tags replaced)

Init 0x4ba620: the second name for this (`self`) is gone; `camera` directly is exact.

## Notes moved from the source (2027-01-01)

### FrW (LEAD)

LEAD (2026-12-25, iteration 355): as a Vec3 with its own Length() ViewFrustum::Init is 15 of 523 bytes off (the order of the sum).

### ViewFrustum::Init (0x4ba620)

FrW (ctor z=1.0f, inline operator*=, Len() = y*y + z*z, then + x*x), then f = sqrt(w.Len()); radius = f.

### ViewFrustum::TestSphereMargin (0x4bad30)

TestSphereMargin: `Vec3 pt(b->center); ... Vec3 dv = pt - *(const Vec3*)(cam + 12);` (a three-float Vec3 constructor
for pt is 19 bytes off); the live copy of the operator- (0x414330) result gives the original its EH frame.
