# Attempt history: src/unk_41b9e0.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x41ba60 `unsigned int CarBody::PlaneMask(const float* planes, const float* p)`

75/75 bytes, 6 differ: plane term p[1]*q[0] loads in the other fld/fmul order and the sign temp sits in the planes slot (esp+0xc) instead of esp+0x10; ~12 source shapes tried.
Today: 24 operand-order/accumulate forms are all identical (6 bytes); a dummy `const float* r = p;` with `r[1] * q[0]` fixes the fmul order (2 bytes left, only the sign temp slot esp+0xc vs 0x10) but is a steering copy, not kept; decl-order/loop-form/planes++ variants leave the slot unchanged.
Later 2026-12-03: ~30 more forms (float copies of p, sign copy locals, extra locals, planes/p reassigned): none fix the slot. The original's sign temp is p's dead arg slot (esp+0x10 after 2 pushes), ours reuses planes' slot (esp+0xc).
Bit i is set when p lies on the negative side of plane i (6 planes of a,b,c,d).
2026-12-03 (late): advancing `planes` itself (planes++, planes += 4) instead of a q pointer fixes the fmul order: 6 -> 2.
Left: the sign temp lands in planes' dead arg slot [esp+0xc]; the original uses p's [esp+0x10]. Tried d declared outside
the loop, mask/bit order, countdown loop, `>> 31` / `(int) < 0` / byte sign tests: no slot change.
2026-12-04: EXACT. Indexing the planes as `planes + 4 * i` (no advancing pointer) gives the biased pointer, the p[1] fmul order and the sign temp in p's slot; `p[1] * pl[1]` operand order picks the fld order.

## 0x41bab0 `CarBody::CarBody(const CarBody* proto, float m, const DWORD* s, const DWORD* u)`

Matched 2026-11-16: zero-store groups live in inline free helpers (Z3), so they keep source position against the EH-state and vtable stores.
