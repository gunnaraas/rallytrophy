# Attempt history: src/mesh_triangle_cache.cpp

Moved verbatim from the source comments of functions that are now exact.

## 0x4bc390 `MeshTriangleCache::MeshTriangleCache`

532 vs 573 bytes. Same call sequence and EH states; the original has an ebp frame (cause unknown), walks the index
array as a byte offset read three times with post-increments, and reloads the group's index pointer every triangle.
2026-12-04 loop rung 3: the ebp frame comes from the original's inline x87 cross helper (the CrossAsm block of
unk_420490.cpp): using it gives 561 bytes / 406 differing, not kept because the function is not exact and the C++
cross reads better. Kept: while (triangle < group->triangle_count) with a running index `next` (568 / 491). Left:
register roles (original this in ebx, record offset spilled), pointer spills after each operator-. ~30 variants.
2026-12-05 (math.h f-wrapper sweep): 491 -> 490 bytes (568 vs 573), insdiff lines unchanged (253): `sqrtf` for the normal length. Marginal.
2026-12-06 rung 10: the original cross IS the CrossAsm block (instruction-identical, ebp frame included) and the e1/e2 operator- temporaries die inside the cross statement (the EH state byte flips before the normalise): X87Cross(record->normal, Floats(p1 - p0), Floats(p2 - p0)) with expression temporaries, (float)sqrt: 568 -> 555 bytes (orig 573), 490 -> 405 differing, insdiff --norm 253 -> 132. Middle (cross..normalise) now aligned. Left: original keeps this in ebx and updates triangle++ and the record byte offset at the loop bottom (record = base+offset from two stack slots, esi=this-independent); for/while with records[i], a hand byte offset, or offset at the bottom all make VC6 strength-reduce the record pointer instead (545-547 bytes, 117-120 lines but 421 bytes). Not exact.
2026-12-09 rung 2: EXACT, 555 -> 573 bytes, 405 -> 0 differing (insdiff 104 -> 0): void* local for push_back (568/35), array pointer kept as void* and cast per triangle (572/28), for loop with triangle++ at the bottom (573/2), (z + y) + x grouping of the plane offset (0). ~35 compiles.

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
            record->normal.x *= inverse_length;
            record->normal.y *= inverse_length;
            record->normal.z *= inverse_length;
```

## Notes moved from the source (2027-01-01)

### MeshTriangleCache::MeshTriangleCache (0x4bc390)

One record per triangle of every chunk: circumcircle, unit normal and plane offset (normal . p0).
FUNCTION: RALLYTROPHY 0x4bc390
The record pointer is recomputed per triangle, the loop is a for with triangle++ at the bottom, and the plane offset keeps its
explicit (z + y) + x grouping.
History: analysis/history/mesh_triangle_cache.md
