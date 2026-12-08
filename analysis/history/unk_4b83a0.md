# Attempt history: src/unk_4b83a0.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4b8640 `SceneEntry::SceneEntry(): flag2c(0), meshes(), sets()`

reason: original loads the uninitialised allocator byte into dl twice; ours uses cl then dl
Tried 2026-10-30 night: zeroing-statement orders, ml()/sets()/SetVec() init forms, explicit allocator args, plain std::vector sets; all 2-5 insns differ, ours hoists the sets allocator load into dl and uses cl for the meshes one.
Tried 2026-10-31 re-pass: 16 more variants (all 5! store orders sampled, chained zero, explicit ml(), shared int z, volatile on verts/count40/pad50, dead volatile char local, placement-new sets) 2-6 insns differ; permute -r 40 best 2 insns, no MATCH; still the uninitialised allocator-byte load (dl before xor vs ours hoisted dl + cl).
Pass 2026-11-14: EntryMeshList ctor now flag2c(0), meshes() {} (header): 2 -> 1 insns differ (13 bytes); the flag store now precedes the meshes zero stores, original stores it after them; allocator-byte regs (dl,dl) still differ.
Pass 2026-11-16: allocator-temp angles (MeshVec(const allocator_type& = ...) ctor, flag2c after meshes(), flag2c in body, sets() variants, flag2c declared-init order) no gain; 1-insn/13-byte form kept. Explicit std::allocator args do not compile (no allocator ctor on MeshVec/SetVec).

## 0x4b8680 `SceneEntry& SceneEntry::operator=(const SceneEntry& o)`

SYMBOL: ??4SceneEntry@@QAEAAV0@ABV0@@Z
reason: draft of the deep-copy assignment
Tried 2026-10-30 night: 366->53 insns differ (delete data4c, inline sets.size(), EntryMesh copy ctor + 0x38 size, unrolled head copy, memcpy, no sets push (the original leaks the copied sets, then calls LinkDeformVertices 0x4b9170 and returns its eax)); still differs: original keeps `this` in [esp+0x18] and reuses ebp for the new set, has an unused zero-init local at esp+0x14 (a dummy volatile local gave 46 but is unfaithful), and Erase arg load order.
Tried 2026-11-01 re-pass: 53->7 insns differ (same size 871): Erase via local SetVec*/MeshVec* pointers (push order, no this-spill needed), sets guard as size()>0, volatile dummy int zz=0 stored before both Erase blocks (original has an unused zero store at esp+0x14); 45 variants + permute -r 40 (best 7). Remaining: m (EntryMesh* temp) takes slot esp+0x14 and the new[] temps esp+0x10 where the original has them swapped (zz/new temps at 0x14, m at 0x10), plus the two zz stores placed one slot off.
