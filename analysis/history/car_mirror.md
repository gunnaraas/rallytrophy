# Attempt history: src/car_mirror.cpp (formerly src/unk_464ab0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x464ef0 `void Car::FUN_00464ef0(float dt)`

2026-12-04 rung 0: fixed 2 relocation targets (mirror x/y: `DAT * pos` operand order, via local compound assignment)
Reusing the member expression for eye height before declaring the matrix pointer reproduces the original's
in-place `add eax,0x60` schedule. Exact 1230-byte match, 108 relocations.

Moved from the source on 2026-12-25 (iteration 361); an unused local removed (same bytes):

```cpp
    float* result = &s_view.position.x;
```

2026-12-28 (iteration 364): a local for the fog density replaces the PassFloat helper (still tagged; the whole assignment of the fog is 24 bytes off). The replaced lines:

```cpp
// Passes a float through an inline function's parameter (the copy then goes through the FPU).
// fakematch: 2026-12-25 (iteration 361, untagged until now): the helper is ours; the plain copy of fog.z is an integer move (24 bytes differ).
inline float PassFloat(float v)
{
    return v;
}
    this->stage->CollectVisible(&s_view, &s_context);
    // Whole assignments as in the race loop; the density goes through the FPU (PassFloat).
    ctx->fog.z = PassFloat(stage->scene.fog.z);
```

## 2026-12-28 (audit of the replaced tags)

0x464c10, 0x464ef0: eye.z before eye.y tagged (y first: 642 bytes instead of 645, 1227 instead of 1230). The remark on a matrix alias described code that is gone.
