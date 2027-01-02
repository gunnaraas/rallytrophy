# Attempt history: src/rec_pool.cpp

Moved from the source on 2026-12-25 (iteration 361); an unused helper, no caller left.

```cpp
static inline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline int RoundF(float v)
static __forceinline void SetControl(float& field, float value)
```

## 2026-12-28 (fakematch tags replaced)

Push 0x4013c0: Car::SetThrottle, Car::SetHandbrake, Car::SetSteering and Drivetrain::SetClutch instead of SetControl on the members; SetControl is left for shiftProgress, which has no setter in include/car.h
(plain assignment 11 bytes; with a setter exact).

## Notes moved from the source (2027-01-01)

### RecPool::Push (0x4013c0)

`t = clock - a; t /= b - a;` and the throttle, handbrake and clutch stores through the inline setters of Car and Drivetrain are
load-bearing.

## RecPool::Push 0x4013c0, 2027-01-01

With `car->shiftProgress = Lerp8(..)` 10 bytes differ; a random search from there: 22,080 forms, none exact.
