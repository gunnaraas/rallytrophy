# Attempt history: src/car_sun_factor.cpp (formerly src/unk_45dac0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x45dac0 `float Car::SunFactor(void* models)`

Was: NONMATCHING, 102 of 921 bytes differing (cursor/index registers, cand and hit store order).
One advancing triangle-record cursor for plane fields and nx, alongside the separately advancing tri pointer,
cuts the differing-byte count from 468 to 403. A volatile WORD read assigned to int preserves the target's later
count-load order and 32-bit decrement (422→403). The earlier 422-difference cursor-only variant was invalid
because it passed a stale triangle pointer; this version keeps tri++.
The sequential h assignments follow the target's x87 term order. Cursor/index registers, local homes, and
vertex-index call setup still differ from the target.
Tried 2026-10-30 night: nx via tri->nx and ny via tri->ny (not q[]) plus part/verts/tri/count load order took 101->52 insns; ~20 variants (all-tri fields, unsigned/nonvolatile count, decl order) no better; still differs in count/idx spill order and tri/cursor registers.
Tried 2026-10-31: ny via q[-5] (original reads [edx-0x14]) and parts[i] re-read per field (original loads it twice) 52->50; ~25 more variants (field load order, nx via q[-6] wrong, split h terms, cand store order, unsigned/WORD count) no better; ~50 insns apart, permuter skipped.
2026-11-11: 514 -> 106 bytes, size now exact (921). mesh->parts is a std::vector (SunMeshV view): its operator[]
gives the original's two consecutive loads of parts[i]; count as a plain int (no volatile WORD read); statement
order count, vertices, indices, tri. Left (44 insns): the original keeps i in ebx through the inner loop and the
record cursor in edx, here the cursor takes ebx. No gain: const/non-const operator[], rec[k]/idx[k*3] indexing
(125 insns), all fields through tri (907 bytes), h forms, count types, declaration placement.
2026-11-16 (round 21): cand stored z, x, then y (y computed first) 44 -> 43 insns, 106 -> 105 bytes. No gain: ny via q[-5]
(66 insns), cursor recomputed per iteration, q/tri/idx increment order, unsigned short/for(;;)/--n>0 count, eps hoisted,
signed i, hit field-wise, cand = p.
2026-11-18: h as h = z*q[-4]; h += y*ny; h += x*nx (op= statements) 74 -> 72 raw, 921 bytes. No gain: ny via q[-5] (124, size changes), cand x/z-first or cand = p (76-114), cy after c, literal eps (174), while(n-- >1) (150).
2026-11-18 (agent): cand built x, z, then y as `cand.y = p.y; cand.y -= t;` 105 -> 102 bytes (921 exact). No gain: cand.y=(float)double (104), int-cast copies (106), y after c (102/106), ny via q[-5] alone or in a 64-subset plain-copy search of the h scalars (123+, outer registers swap), 22 permutations of the n/verts/idx/tri load statements (110+ or size change), q declared before n, for(;;) count.
2026-12-05 (rung 10): exact. The record cursor at +0x18 is VC6 strength reduction of indexed access (list[j].field),
not a hand-walked float pointer; only tri (nx, the call, hitTri) walks. Its base offset is the second-earliest
"last referenced" field, so cz as base means the sphere test read cx/cy/cz through one centre pointer in an inline
helper (SphereHit). Also `Vec3 cand(p); cand.y -= t;`, hit = cand before hits++, `for (j = 0; j != n; ...)`.
No gain on the way: all fields indexed with &list[j] for the call (944 bytes), (*tris)[i][j] (979), continue-style exits,
helper taking the record or three float references (base stays +0x14).

## Notes moved from the source (2027-01-01)

### Car::SunFactor (0x45dac0)

FUNCTION: RALLYTROPHY 0x45dac0
How bright the ground under the car is, 0..1: the green part of the vertex colours of the nearest triangle below the middle of the body,
1 if there is none.
The sphere test reads the centre through one reference in inline SphereHit; `Vec3 cand(p); cand.y -= t;`.
History: analysis/history/car_sun_factor.md
The triangle records are walked by one pointer and read through it everywhere.
