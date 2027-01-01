# Attempt history: src/water_animator.cpp (formerly src/unk_46fa80.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x46fc10 `void WaterAnimator::Update()`

Evidence: ev_098aeda40f3866cc5d46de6aa9df644e5a1638f8a9cce76a6f260f691961b0eb; loop and helper calls are documented in
analysis/range-46d830.md. What made it exact (2026-11-11):
- the texture goes to the material's second slot (+4), not +0 (the earlier body wrote the wrong field);
- the clock stamp is read as an int into a local (a float-typed copy is scheduled after the tick conversion);
- the frame index is masked into its own int and the texture held in a local before the store;
- `saved[i]` is indexed (pointer set up after the n > 0 guard, this in edi, esi pushed inside the guard) and v is
  stepped in the for increment (edi stepped before esi);
- uv2 is assigned field by field (CopyV2), so x + 0.5 is taken straight from the subtraction result.

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
        float* p = &m->vertices[i].v;
        copy[i].x = p[-1];
        copy[i].y = p[0];
```

## 2026-12-28 (fakematch tags replaced)

Update 0x46fc10: CopyV2 is CopyVector of include/vec2.h, which Stage::LoadConfig and Stage::LoadSounds use too (tag gone).

## Notes moved from the source (2027-01-01)

### WaterAnimator::Update (0x46fc10)

The picture goes to the material's texture2; the clock stamp is read as an int into a local; the frame index is
masked into its own int; `saved[i]` is indexed and v stepped in the for increment.
