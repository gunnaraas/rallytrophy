# Attempt history: src/unk_47b4c0.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x47c1a0 `void CarEmitterC::SpawnOne(float cost, float scale, float age)`

Was: NONMATCHING (500/500 bytes, 42 differing).
2026-12-03: Set(p->velocity, dir * ...) (inline copy, not operator=) + AddTo for the += chains + store order head/age/lifetime/x/y/z -> 500 bytes, 42 differing (was 502). 120 permutations + 400 random store orders tried; left: head store delayed until after origin.y load, push/lea order of the third operator* call.
Same operations and constants as the original, but the scheduling differs: store order of the particle
initialisation, register choice around the Vec3 temporaries and the first x87 operand order of the += chains.
2026-12-04 (rung 10): exact. Lifetime store before Set(p->position, origin) fixed the init store order (42 -> 26);
the third operator* call's push sat 4 slots late: one more removed copy per component in the first sideways add
(AddToViaLocals) moves it one slot each (26 -> 11 -> 0); second add is plain Vec3::operator+=. ~230 variants.
Emits one particle: a random direction in a cone around dir, widened sideways along axisA/axisB.
