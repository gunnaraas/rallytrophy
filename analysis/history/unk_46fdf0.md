# Attempt history: src/unk_46fdf0.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4701b0 `void BuildColourLuts(const Vec3* light)`

Builds the three 256-entry colour tables (B, G, R) from the light colour.
Was: NONMATCHING, 514/514 bytes, 12 differing: the only
difference is that the stack slots of `c` (original [ebp-4]) and `limit` (original [ebp-8]) are swapped. History:
508 vs 514 before `limit = 1 - channel` became a hoisted local assigned after the zero test and the scaled
channels a Vec3 block (the original reuses the dead argument slot for the loop counter). Tried 2026-12-03: limit
declared before/after c, with/without initialiser, int i first, c as a by-value parameter; slot order did not move.
Later 2026-12-03: also tried c/limit as defaulted by-value params (either order), `limit = 1 - c`, limit first, do-while loop, scope blocks, c assigned late: 12 diff or size changes.
2026-12-04 rung 7 (agent, ~40 compiles): only the c/limit slots of the inlined BuildLut differ (orig c [ebp-4], limit [ebp-8] sharing the fistp temp). Decl order/init points, i first, else-scoped limit, compare direction, c+f, f outside the loop, channel read directly, const float& limit, dim copy, limit inlined as 1-c: 12 bytes or worse; {limit,c}/{c,limit} local struct 14/16. Untested: a nested inline helper for the loop body.
2026-12-04 rung 10 (~100 mini-bench compiles): exact. The slot pattern (c fixed at [ebp-4] in all three loops, limit and the fistp temp alternating between -8/-c, counter temp in the argument slot, frame 0x18) is what VC6 gives when `c` and the loop counter are function-scope locals shared by the three loops and only `limit` is per-loop; per-loop c pools with limit (ours before), function-scope c alone takes the argument slot. Ruled out: local names, decl order, nested loop-body helpers and their argument orders, parameter order/kinds, c as array/struct/volatile, extra uses of c (change code).

## 0x470610 `void ParallelShadow::Create(ShadowEngine* engine, int size)`

Allocates the shadow texture: a render target when the device can draw into textures, else a texture
filled by the software rasteriser through a system-memory copy.
Was: NONMATCHING, 715/715 bytes, 136 differing (volatile unk70 stores). History:
2026-11-17: dropped volatile on unk60 (insdiff 16 -> 14 lines, 136 bytes, 7 insns); only unk70 stays volatile. Tried: Z4/SpInit/per-arg-return __forceinline store helpers, group reorders (all worse, 8-20 insns).
2026-11-18: volatile unk70 removed = 168 bytes (worse than 136, kept); flat stores in any group order, per-group/whole-block __forceinline helpers, St() per-store helpers, Sprite inline members, stores as call-arg helper returns (232), tex/size arg forms, late factory decl (600) all give the same 168 or worse: the scheduler sinks every plain store below the call setup regardless of source position.
Same size (715); older best candidate had 131 differing bytes. Volatile unk60 and unk70 stores move the call-setup
schedule closer to the target's interleaving. Adding volatile unk40 stores regresses to 155 differences; volatile
unk40 alone gives 165, and volatile unk18/unk24 gives 182.
Tried 2026-10-30 night: passing size directly instead of w/h locals in CreateRenderTarget (no change, same 8 insns); original hoists the push ebx/ecx/ecx arg pushes into the middle of the field-store run, which no source reorder tried reproduces.
Tried 2026-10-31 pass 2: all 2x128 volatile-group subsets per arm (best 7 insns with only unk70 volatile, 136 bytes), volatile factory/self/size/tex, zero-flag local, ok-var, w/h order and h=w chains, late tex/factory; permute.py -r 40 found nothing below 8. Original interleaves the arg pushes (0,h | w | tex) and vtable load between store groups; ours always clusters them at the call or hoists the whole setup too early.
Tried 2026-11-16 (round 22): comma-expression stores inside the CreateRenderTarget args, all 56 monotone placements of 5 store groups over the 4 args (with and without volatile unk60/unk70): all score identically (the scheduler ignores source position); sp-> pointer alias, helper-free no-volatile (12 insns), w/h assigned in-arm, factory local late, size direct, swapped unk18/unk24: no gain. Stays 131 bytes / 8 insns.
2026-12-05 rung 10 (~30 compiles): exact, volatiles removed. The four colour quads are written through an inline setter with float parameters (SetColour): VC6 hoists the next call's argument pushes above plain constant stores (all of them, the 168-byte form) but not above stores of a float inline argument, and it takes all four quads as setters to get the original's push/store interleave (any subset: 133-173). unk18/unk24 = 1 are written before the first quad (the original loads the 1 ahead of the unk40 stores; the stores themselves still sink below unk60). Evidence: 1.00 has the same interleave with other constants (0.5f, 0x12), so one shared source shape; LoadCars' SetQuad4 note.
