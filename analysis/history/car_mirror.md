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
