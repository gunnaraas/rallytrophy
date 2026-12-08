# Attempt history: src/unk_46c2c0.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x46c2c0 `Wheel::Wheel()`

Was: NONMATCHING 317/317, 8 bytes (normal.y store before pop edi).
2026-12-04 rung 9: exact. normal set by one SetVector(v, x, y, z) helper (x, z, y) and forceA by ClearVector (z, y, x); either helper alone stays at 8-17 bytes (~1180 variants: per-component helpers, volatile z/x/touching, y position grids).
2026-12-04 rung 7: 144 x/z/y statement-position grids (best still 8), y via Wheel* helper, second __forceinline helper, local/pointer/int/double forms of y (66), chained/reversed touching/active, forceA, surface/steer, unk318/31c orders: no byte below 8.
2026-12-03: ehmap shows nothing missing (vec124 and normal/params/forceA/torqueB already typed); x/z swap or chained, `float one` y, early y: 10-66 B, no gain (still 8).
2026-11-18: F11 chains (x=z=0 either order, y before/after), x/z helper with plain y (66 bytes: y sinks to the very end, pop edi before x/z), y at every later position, y grouped in helper with x/z/touching/active, Z-only helpers, y via float& / One(): all 8 bytes (helper y) or 66 (plain y); none moved pop edi past one store.
2026-11-16 round 12: SetNormalY moved to every later statement position (2-3 insns worse), helpers for x/z, y+touching/active, flat/volatile y at every position: none beat 1 insn. pop edi always lands right after the y store (original: after z, before y).
2026-11-16: normal.y via inline SetNormalY (no volatile) 27 bytes/2 insns -> 8 bytes/1 insn; only the y store still lands before pop edi (original after). Vec3 ctor (init list 11 insns, body temp 15), flat x/y/z permutations, helper/reference/pointer forms all 2+ insns.
2026-11-12: the early ecx reload is the epilogue's fs:0 restore load; the original schedules it before the x/z stores and the y=1 store after pop edi. Whole-vector forms (inline Set helper, Vec3(0,1,0) temporary or named copy, static const, x/y/z orders) are 2 insns or worse (temporaries add a 16-byte stack copy).
Same size (317). Making only normal.y volatile reduces the mismatch from 66 to 27 bytes, but the target reloads ecx
before the three stores and pops edi between z and y; this build reloads ecx and pops edi afterward. Volatile x or z
individually, with y volatile, leaves the 27-byte diff unchanged. Plain objcmp.
Tried 2026-10-30 night: volatile on x/z/y/touching/active in 14 combos plus reorders of the normal stores; best stays 27 bytes (y volatile only), none moves the ecx reload or pop edi.
Tried 2026-10-31 re-pass: ~20 more barrier variants (this-cast volatile on x/z/y, Wheel* volatile self, volatile touching/active, volatile dummy reads of x/touching, y moved after touching) all >= 2 insns/27 bytes or worse; permute.py -r 40 stayed at (2, 27); ecx reload + pop edi still land after the y store.

## 0x46d5d0 `void Wheel::IntegrateSpin(float dt)`

Was: NONMATCHING 281/281 bytes, 2 differing (2026-12-04): brakeTorque/wheelTorque spill slots swapped.
2026-12-04 rung 9: exact. The "swapped slot" was a semantic bug: the original's in-branch fadd/fstp [esp+8] (after push edi) is the I slot, so the drivetrain term adds to the inertia, not to wheelTorque.
Was: built 281 vs original 281 bytes, 22 differing: original reads car->0x130 before the fstp and keeps lea edi; the zero-spin
branch is emitted first in the original (here last); original copies inertia/extraTorque into locals up front.
2026-12-03b: 22 -> 18 bytes: af/as float temps with `af > as` fix the fabs load order and compare direction; left: stack slots of I/wheelTorque swapped, car->0x130 load/lea edi (20+ declaration/split-decl/helper variants no change).
2026-12-04: 18 -> 2 bytes: ((WheelCar*)car)->drive used directly at both calls (no Drivetrain local/reference; fixes car->0x130 load + lea edi) and `I = 1.0f / I` reusing the inertia local (fixes I/wheelTorque slots); left: brakeTorque/wheelTorque spill slots swapped (0xc vs 8; decl order, += forms, expression forms no change).
2026-12-03: tried fabs(f) inline/af/as temps, !(>=)/swapped compares, declaration orders of I/wheelTorque/brake, Drivetrain* instead of reference: all >= 22 bytes.
