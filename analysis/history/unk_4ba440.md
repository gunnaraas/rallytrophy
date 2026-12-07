# Attempt history: src/unk_4ba440.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4ba620 `void ViewFrustum::Init(FrustumDevice* device)`

2026-11-18: MATCH. FrW (ctor z=1.0f, inline operator*= scaling x,y,z, Len() `float l = y*y + z*z; return l + x*x;`) then f = sqrt(w.Len()); radius = f.
2026-11-17: `f = sqrt(..); radius = f;` gives the original's fstp st(N) tail (7 -> 6 insns); left: w.x/w.y stored (w address-taken in the original); pointer/ref/reused-t forms no better.
2026-11-16 pass 3: ~40 more tail variants (x-first sums, w.z=f, float locals, inline helpers, double r, FrLen helper) gave no gain; the original keeps w.x/w.y stores (fstp/fst) that ours drops. double r reaches 6 insns but 39 bytes, still 517 vs 523.
Semantics complete (inline-asm Xform/Rot, EBP frame). 66->47 insns differ: i-indexed loop over planes/tplanes + if/else idx stores.
Tried 2026-10-31 re-pass: ~35 variants (param-slot counter, q-pointer vs indexed, ternary vs if/else, 6 dot orders (original y,z,x kept), while/!= loops, t hoisted, a/c tail forms, volatile self); still differs: original has one induction pointer q with jmp-to-test loop and lea of P/T after the first Xform, esi/edi prologue swapped, tail a/c in stack temps.
2026-11-13 pass 2: 16 -> ~7 insns (37 bytes differ): Rot arg P/T inline, tail a/c as a ScenePoint w (stack slots shared with t) + float f copy of farD; still missing the kept stores of w.x/w.y (original does fstp/fld of both). 2026-11-13 pass 1: 44 -> 16 insns differ (500 -> 505 vs 523 bytes): ScenePoint (header) operator* for the 0x40b0c0 call, P/T locals declared after XformSelf and Rot called with &tplanes[4*i] inline. Remaining: Rot slot stores in m,p,o order (ours p,m,o; param permutations did not change it), a/c tail kept in stack temps in the original (volatile/array/ref/address-taken forms all worse).
2026-11-14 round 11: no gain (7 insns/37 bytes unchanged) over ~20 tail variants (ref/ptr aliases, ScenePoint copy, double temps, w.z=f, operator*, folded ctor args, split sums): only the tail differs, original stores w.x (fstp) and reloads it for x*x while y/f stay on the FPU stack.
