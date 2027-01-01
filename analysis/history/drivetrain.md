# Attempt history: src/drivetrain.cpp (formerly src/unk_46a8a0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x46ae70 `float Drivetrain::TorqueAtRpm(float rpm)`

Was: NONMATCHING
built 311 vs original 307 bytes: the shared `fld rpm` before the branch is not hoisted and the Spline argument loads interleave with the t/t^2/t^3 stores. Tried d-local, swapped branches, p0..p3 locals, SetPowers helper.
2026-12-03: also tried u.y = u.x*u.x forms (122 bytes), c = &curve[i] pointer (297 bytes), non-inline SetPowers (308 bytes), shared rpm local, swapped/flattened branches, p0..p3 before SetPowers (worse): scheduler still sinks the u stores below the arg loads.
2026-12-04: size gap closed (311 -> 307, 122 -> 61 differing): `float x = ...;` declared BEFORE `Vec3Slot u;` with the three stores written inline (no SetPowers). ~28 more variants (u.z = u.y*x, x2 local, reverse store order 60, p-locals, const TorquePoint* c, double y, Vec3Slot() init) gave 60-61 or worse; still left: the u stores sit after the arg loads, and the shared fld rpm / jl order.
2026-12-04 (rung 10): EXACT. The original built u with a three-float constructor (`SplineParam u(x, x * x, x * x * x)`, file-local; the same ctor on Vec3Slot itself matched too but broke SnowFall::SnowFall): stores made inside construction stay ahead of the Spline argument loads; plain member stores get sunk to the call.

## 0x46b940 `float Drivetrain::IntegrateEngineSpeed(float dt, float wheelSpeed)`

2026-12-04 rung 0: fixed 1 relocation target (rad/s constant was 1 ulp low: 0.10471976f)
Moves the engine speed toward the speed the wheels impose through the clutch; returns the wheel
speed the engine speed corresponds to.

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    dst->x = v.x;
    dst->y = v.y;
    dst->z = v.z;
// ----
        r = ratio[g + 2];
        r *= endRatio;
// ----
        sum = car->wheel[1].spin;
        sum += car->wheel[0].spin;
```

## Notes moved from the source (2027-01-01)

### File: Drivetrain 0x46a8a0..0x46bb5f

```
// Map: analysis/range-46a8a0.md section 2. File A of four (0x46bb90 CarSnapshot, 0x46c2c0 Wheel and
// 0x46d720 SpringFollower follow in their own files).
```

### Drivetrain::TorqueAtRpm 0x46ae70

```
// u is built with the three-float constructor of Vec3Slot, and `float x = ...;` is declared before it.
```

### Drivetrain::SelectGear 0x46b020

```
// Copy construction and dot-product source order preserve VC6 copy/EH scheduling.
```
