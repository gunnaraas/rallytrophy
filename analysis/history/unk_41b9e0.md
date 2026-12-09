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

## CarBody::Integrate 0x41c010 (old NONMATCHING notes)

NONMATCHING: RALLYTROPHY 0x41c010
built 523 vs original 523 bytes (143 differ, insdiff --norm 98 -> 22 lines; EBP frame and the Rot3 block match). Left (older text, see 2026-12-08): the original reads force/torque.x straight into st0
and copies only y,z to stack temps with k=dt in a stack slot, and its zero stores sit after the angMom adds; ours keeps x in a temp and hoists the
stores. Tried Scale/ScaleBy/by-value/AddScaled/pointer helper shapes.
2026-12-04 (rung 3): ~60 more forms (float x,y,z locals, t.y/t.z-only temps, k-first/by-value/reference helper params, ZA/ZB zero helpers, int-aliased k):
none beat 422 without a DWORD alias on k (`*(DWORD*)&k = *(DWORD*)&dt` + t.y/t.z copies + zero-store helper + `m.x = t.x + m.x` gives 523 bytes, 352 differ, but is steering-only and not exact, so not kept). x*k always goes through a temp, never stays in st0.
2026-12-08 (rung 2): size closed. Plain `IV t = { force.x, force.y, force.z }; float k = dt; t.x *= k; ...; linMom += t;` (members, no `*(IV*)&force` cast, which put force/torque in esi/edi) plus the zero stores as Z3(force) etc. (z,y,x order). Left 22 lines: original does `fld y; fmul k` (we do `fld k; fmul y`, k*y/y*k/helper/by-value/IVm method/DV forms all identical) and does not hoist the torque.y/z copies above the first fstp. ~45 compiles.
2026-12-06 (rung 10): out-of-line Vec3::operator* (`linMom += force * dt`) 483 bytes, 482 differ: worse (it adds calls); reverted.
- 2026-12-09 (rung 1): EXACT with `ScenePoint t(force); float k = dt; t.x *= k; t.y *= k; t.z *= k; linMom += t;` (inline copy ctor instead of `IV t = {...}`; ~17 compiles).
