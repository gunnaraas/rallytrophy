# Attempt history: src/light.cpp (formerly src/unk_4ba440.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4ba620 `void ViewFrustum::Init(FrustumDevice* device)`

2026-11-18: MATCH. FrW (ctor z=1.0f, inline operator*= scaling x,y,z, Len() `float l = y*y + z*z; return l + x*x;`) then f = sqrt(w.Len()); radius = f.
2026-11-17: `f = sqrt(..); radius = f;` gives the original's fstp st(N) tail (7 -> 6 insns); left: w.x/w.y stored (w address-taken in the original); pointer/ref/reused-t forms no better.
2026-11-16 pass 3: ~40 more tail variants (x-first sums, w.z=f, float locals, inline helpers, double r, FrLen helper) gave no gain; the original keeps w.x/w.y stores (fstp/fst) that ours drops. double r reaches 6 insns but 39 bytes, still 517 vs 523.
Semantics complete (inline-asm Xform/Rot, EBP frame). 66->47 insns differ: i-indexed loop over planes/tplanes + if/else idx stores.
Tried 2026-10-31 re-pass: ~35 variants (param-slot counter, q-pointer vs indexed, ternary vs if/else, 6 dot orders (original y,z,x kept), while/!= loops, t hoisted, a/c tail forms, volatile self); still differs: original has one induction pointer q with jmp-to-test loop and lea of P/T after the first Xform, esi/edi prologue swapped, tail a/c in stack temps.
2026-11-13 pass 2: 16 -> ~7 insns (37 bytes differ): Rot arg P/T inline, tail a/c as a ScenePoint w (stack slots shared with t) + float f copy of farD; still missing the kept stores of w.x/w.y (original does fstp/fld of both). 2026-11-13 pass 1: 44 -> 16 insns differ (500 -> 505 vs 523 bytes): ScenePoint (header) operator* for the 0x40b0c0 call, P/T locals declared after XformSelf and Rot called with &tplanes[4*i] inline. Remaining: Rot slot stores in m,p,o order (ours p,m,o; param permutations did not change it), a/c tail kept in stack temps in the original (volatile/array/ref/address-taken forms all worse).
2026-11-14 round 11: no gain (7 insns/37 bytes unchanged) over ~20 tail variants (ref/ptr aliases, ScenePoint copy, double temps, w.z=f, operator*, folded ctor args, split sums): only the tail differs, original stores w.x (fstp) and reloads it for x*x while y/f stay on the FPU stack.
## 0x4bb170 `void SegmentInfo::Update(...)`

Segment b-a, its length and unit direction, and the plane distance of a along it. Original keeps diff in x87
registers with y/z spilled through two stack temporaries (31 insns / 142 bytes differ, 152 vs 167 bytes).
2026-12-04 rung 3 (~40 compiles): the original stores b to diff and to a stack temp (t1/t2 reused as t1-a1) with
fst pairs and chains dir[i]=diff[i]=d. Tried float locals, V3 struct/array locals, ctor+Sub struct (181+ bytes),
double d0 (158 bytes, 144 differ), Scale3 helper, chained d0=(diff[0]=..): VC6 turns pure copies into eax movs,
never the fst pair. Best was a chained-local rewrite at 154 bytes / 141 differing: not kept (1 byte, much less readable).
2026-12-06 rung 10 (~300 mini-bench compiles): a pointer-based CopyVec3(diff, b) keeps the real b->diff stores and the
y/z temporaries (VC6 folds plain member copies); x subtracted+stored first, dir[1]/dir[2] from the locals, len, then
dir[0] = x last (x stays on the x87 stack under len: fstp len; fstp dir0). Front through fsqrt is now identical.
Left: the original reloads len (fstp len, fld len, fdivr) and scales dir from MEMORY (dir[1..2] not forwarded from the
y/z locals; ours forwards them and uses fst/fxch). Scale3/Norm3 pointer helpers, int-copy of dir, chains, Set3: no gain.
2026-12-08 (iteration 76, ~55 compiles): EXACT. The y/z temporaries stay on the stack when dir[1]/dir[2] are stored
AFTER len (dir[0] = x; dir[1] = y; dir[2] = z) and the scaling goes through a pointer helper (Scale3), so dir is
re-read from memory; dist through Dot3(a, dir) gives the a*dir operand order; len is read through a pointer.

## Notes moved from the source (2027-01-01)

### unit borders

Shadow caster hierarchy, translation unit 0x4ba440..0x4ba5a0 (ctype pair 0x4ba5c0): the light constructors.

### Light::Light (0x4ba440)

FUNCTION: RALLYTROPHY 0x4ba440
Three empty-destructor members (header) reproduce the original EH state 3 after the base constructor.

### Light::~Light (0x4ba5f0)

The inline destructor, behind the guard pair; those of DirectionalLight and SpotLight are the same bytes and merged with it.
