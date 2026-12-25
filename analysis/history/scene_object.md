# Attempt history: src/scene_object.cpp

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline float Row(const Vec3& d, const float* m) { return d.x * m[0] + d.y * m[1] + d.z * m[2]; }
```
