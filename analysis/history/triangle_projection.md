# Attempt history: src/triangle_projection.cpp

Moved from the source on 2026-12-25 (iteration 361); a comment that no longer describes the code:

```cpp
// Int-pun copies in forceinline helpers
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline void CopyBits(float* dst, const float* src)
static __forceinline void SubFrom(float* dst, const float* s)
// Int-pun copies in forceinline helpers (CopyBits then SubFrom per edge); a plain loop gets forwarded by VC6 and
static __forceinline int FloatBits(float f) { return *(int*)&f; }
static __forceinline float Dot(const float* a,const float* b) {return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
```

## 2026-12-28 (traced, nothing replaced)

With Vec3 pointers and Vec3 members (`const Vec3* v[3]; Vec3 e, f, n;`) Init is exact with plain vector operations and EdgeDist without the second name for this; Overlap
still needs `t` (one symbol at the head). CarBody::CollideWith 0x41d7d0 then differs by 22 lines unless it passes `(const Vec3*)&...position.x`, which says that the original passed
float pointers there. In the present float form EdgeDist without `t` is off by 4 to 8 bytes in every argument order.
