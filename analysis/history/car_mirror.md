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

## 2027-01-01: fakematch tags looked at again

`eye.y` reads `ownBounds.min.y` in place of `world.m[17]` (the same address, past the matrix); both functions stay exact.

0x464c10: 920 forms searched from the text with y first gave 5 exact ones; in all of them z is set before y. The order of the operands in the sum is free.
A constructor call or Vec3::Set with the three values gives 253 differing bytes or more.

0x464ef0: 8240 searched forms without the fog local and with y first, none exact. `ctx->fog.Set(x, y, z)` is 1 byte too long (326 differ).

## 2027-01-01: eye.z before eye.y, 0x464c10 and 0x464ef0

Evidence for the tags on the order, which stay: ViewManager::UpdatePose (0x456b10) builds its point from the same box in the same order, and swapping the two lines
there changes 6 bytes as well. With y first both mirror functions are 3 bytes shorter.

### DrawMirror 0x464ef0, the fog

The local `density` (read first, stored last) is replaced by `fog.Z()` in the order x, y, z. 5819 forms of the lines from CollectVisible to fogMode and 17429
texts with `ctx->fog = stage->scene.fog` or Vec3::Set and accessors elsewhere were compiled: every exact one reads z through the accessor and x and y as
members, so the tag stays.

## 2027-01-02: the fog and the order of eye.z and eye.y
- Fog as a Vec2 range and a float density (the keys FogRange and FogDensity of the stage's ini): `SetFog(const Vec2& range, float density)` is exact in DrawMirror,
  but RaceSession::RaceLoop 0x493650 needs the density copied as an integer. None of 280 setters is exact in both, and with the two members LoadConfig 0x411600
  differs in 3 bytes. Not merged.
- The camera set-up as one function for 0x464c10 and 0x464ef0, or only the eye point (216 forms): 6 lines at best, and y before z is wrong in each.

## 2027-01-02: the fog, no further form

RaceSession::RaceLoop 0x493650 copies the density as an integer, so it is a plain assignment there, and a setter or an accessor would serve DrawMirror alone. Whatever class holds the three values,
that is one user, so the tag stays as it is and the fog stays a Vec3. No new forms were compiled.
## SetupMirrorCamera 0x464c10, 2027-01-02: nothing replaced

52 forms of the eye: y before z gives 279 differing bytes at best. In the original the earlier copy of center.z is not removed, so the z store stands first.
