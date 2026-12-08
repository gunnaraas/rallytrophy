# Attempt history: src/unk_40a7b0.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x40a7f0 `void U40A7B0Owner::Sync()`

Was: NONMATCHING, 9 bytes.
Only the scheduling of the y store differs (original stores z before y; 4 bytes reordered).
2026-12-03: 25+ forms (local temps, order permutations, __forceinline setter, pos as a 3-float struct copy) all worse than 9 bytes.
2026-12-04 (rung 7): ~28 more forms (z-before-y orders with float/int temps, float* pairs, V3 struct views, pointer locals) all >= 10 bytes; no gain.
2026-12-04 (loop): CopyPos(d, s) forceinline/inline helper, an inline Target::Place(pos, mat) member, a free forceinline Place(t, p, m) (mat first: 33), a `U40A7B0Target* t` local: 15 bytes or worse; the original's x, z, then y-after-lea order is not reached.
2026-12-04 (rung 10): exact. Two things together: the position copy is an inline Vec3 operator= (x, y, z member stores; alone it sinks the y store past the rep movs) AND the matrix copy is an element loop over m[16] rather than a struct assignment (alone: no change). Standalone bench, 60 variants.
