# Attempt history: src/scene_object.cpp

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline float Row(const Vec3& d, const float* m) { return d.x * m[0] + d.y * m[1] + d.z * m[2]; }
```

## 2026-12-28 (fakematch tags replaced)

SceneNode::SceneNode 0x4b2830: Vec3::Clear instead of a file-local SetZero(Vec3&).

## 2026-12-28 (LightMask 0x4b3050, traced, nothing replaced)

Lead without goto: in the flag-4 loop `switch (s->kind) { case 2: { ...; if (distSq >= reach * reach) break; if (distSq >= radius * radius) { cone test; break; } } case 1: mask |= bit; }` (kind 2 falls
through to kind 1), with no `end` local. Registers and stack slots are the original's; 992 bytes instead of 997: the shared `mask |= bit` stands behind the cone test, in the original in front of it.
With an `end` local 62 lines; both cases with their own `mask |= bit` 191; the test as one inline function for both loops: not expanded, or 211.
