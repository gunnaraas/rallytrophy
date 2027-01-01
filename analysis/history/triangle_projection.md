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

## 2026-12-28 (vectors instead of float arrays, three fakematch tags replaced)

Tri3 has Vec3 pointers and members now and the base TriangleProjection is gone; so are CopyBits, SubFrom, the file's own Dot and the second names for `this`.
Init 0x4b5920: `e = *b; e -= *a;` and so on. SegmentHit 0x4b6800: exact with the members directly.
Overlap 0x4b59b0: exact with one argument order (normal first) in all six plane distances. Two things were wrong before, both ours: FloatValueBits (by value) where FloatBits
(by reference) gives each test one symbol number more, and the two locals of the swaps (`tmp`, `t2`), one number too many; they are std::swap now (a Sort helper or a
Swap of our own gives the same bytes). Computed from a trace: the vertex pointers a, b, c have the numbers 6, 5, 4 and normal 3 (mod 8), so the three references
to n must be 2, 3, 4 and the three to v[i] 1, 2, 3.
Edges and Point take the components through Axis(), which must return a reference (by value 2 and 172 bytes differ).

## Notes moved from the source (2027-01-01)

### Tri3::Overlap (0x4b59b0), the fabsf calls

fabsf: its own float parameter holds the axis=0 init back.
