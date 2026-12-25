# Attempt history: src/sound_source.cpp (formerly src/unk_49b630.cpp)

Moved verbatim from the source comments of functions that are now exact.

## 0x49b670 `void SoundSource::Reset()`

Same stores; the compiler schedules the 0.1f stores before the sample/flag stores (20 bytes differ; fixed by the 2026-12-08 e1 line below).
2026-12-03 tried: group reorders (46 worse), chained assigns, float lo/hi locals, __forceinline store-group helpers (no change), volatile barriers (25-71 worse).
2026-12-04 (rung 7) tried ~60 more: random statement swaps, 8 hand orders, chained assigns for bools/min/max, float hi local, 0.1 stores moved after position; VC6 canonicalizes the order (20 bytes unchanged) or worsens (22-65). No typed-member lever: all members already typed, no raw offsets here.
2026-12-04 (loop): the original loads 0.1f into edx before the sample/bool stores but sinks the two 0.1f stores after them; forceinline SetDistances/SetNear/SetFar helpers in six placements: 20 bytes at best (44-46 when the near pair moves first).
2026-12-04 (rung 10): ~1800 bench compiles, still 20. It is the /G6 scheduler: zero stores have no successors, so the sample/bool group waits until every edx chain (store pair -> next constant load) has gone. The original layout needs that group and the 0.1f pair to be level, which our build gives only when the -1.0f pair is absent/unregistered, or when a basic-block boundary sits before position (a real `if (this == 0) return;` there gives the exact order plus the branch). No code-free source form makes that boundary: 630 group orders, 900 random statement moves, {}/do-while/switch/for/label/__asm/try wrappers, folded ifs, inline Vector3 Zero/Fill/Set/operator=, memset, temp Vector3, this-copy, static inline second half, char/bitfield bools, 24 compiler flags.
2026-12-05 (rung 10, after the DrawField tail-merge lever): ~15 more: member copies (far = baseMax, near = baseMin, max = min, loopEnd = voice, near-first copies) all 20 (22 for the copy-first order); identical-arm if/else around the position group or sample store (this/loopStart/state/position.x conditions) keep the branch (114-132B) or stay at 20.
2026-12-08 (rung 1): ~22 more, none new: chained position/velocity/rate/state assigns (z,y,x stores), 8 hand group orders, lo/hi float locals, local struct {lo,hi}, near=base chains, bool order; all 20 or 21-53 worse.
2026-12-08 (e1): EXACT. The 0.1f pair written through an int-indexed forceinline helper (NOTES 77) is scheduled after the sample/bool stores; loops are not unrolled, indexing the 0.001f pair or the bools too is worse (25-30).

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    position.x = p->x;
    position.y = p->y;
    position.z = p->z;
```
