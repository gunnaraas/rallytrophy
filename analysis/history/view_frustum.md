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
