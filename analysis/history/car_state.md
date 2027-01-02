# Attempt history: src/car_state.cpp (formerly src/unk_4654f0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4658a0 `void Car::FUN_004658a0(PlayerSample* packet)`

Was: NONMATCHING, 926/926 bytes, 129 differing (history below).
2026-12-05 (rung 10): exact, ~330 compiles. Three causes, each an inline-helper/member shape: (1) the hit-normal
induction base +8 and the whole second loop: the normal is copied by an inline CopyVector helper and the wheel
position by the Vec3 copy constructor followed by `local.y -= ...` (no int/volatile reads); (2) the control stores
stay in source order (steerSet, steer, gear, rpm; body pointer loaded last) because the handbrake, steer and rpm
stores go through inline accessors returning a sub-object pointer (Controls, Drive), with rpm/gear read into locals
rpm first; (3) the 13 body dwords are in plain packet order: the four rotation words through the local `b`, position
and velocities through V->body (re-read member), which gives the original's late unk158 store. Did not help: Vec3
struct assignment (948 bytes), float-typed body copies, struct/memcpy body copies (897 bytes), member setter
functions, all 120 orders of the body[2..6] stores (best 8), an int local for body[3] (949 bytes).
2026-11-18 (not kept): all 240 orders of the front block (steer, gear, rpm, b0, steerSet volatile/plain): best raw 57 -> 55 but norm 79 -> 85. Hunks 3-6 are one cause: the original's strength-reduced hit-normal base is hitNormal[i]+8 (`lea ecx,[esi+0x1e0c]`, copies to [ebx-8],[ebx-4],[ebx]), ours +0; in-body `&hitNormal[i][2]` pointer, loop-carried hn += 3, int nz read first, int b3 local all change the size (924-949). No vector math here (packet unpack), so the x87 vector forms do not apply.
2026-11-17 (~80 compiles, 24 insns unchanged): orig induction base is hitNormal[i]+8 (ours +0); normal-copy orders move the base but never to +8; 60 front-block orders: plain steerSet store hoists, volatile is the closest.
2026-11-16 r22: 145->129 bytes differ, 45->24 insns: int b0 = state->body[0] hoisted above the steerSet store, position[1] stored before position[2], x/z ints + wheelY loaded before Vec3 local. No gain: steerSet/gear/rpm reorders, hn=&hitNormal[0][2] induction (+15..+36 bytes), b1/b2/b3 locals (spill, 949 bytes).
2026-11-10: 926/926 bytes, 145 differ (was 913 bytes, 338). The 13 body dwords are assigned in the original's
store order: unk14c, unk150, unk154, position[0], unk158, position[2], position[1], then vel[0..5].
Earlier the same day: The contact branch re-reads V->surface[i] for each
use (no idx local; the original reloads it through its induction pointer three times), copies friction through a
float temp (fld/fstp in the original) and the two params through an int pointer; rpm is assigned before gear.
Left: the steerSet store sits between the handbrake and steer stores in the original; the 13 body dwords are
stored 14c,150,154,pos0,158,pos1,pos2,vel.. there (whole-struct Q4/V3/V6 copies: worse); register roles at the
second loop's setup (eax/ecx/edx rotated) and the hit-normal induction pointer base (+0x1e0c vs +0x1e04).
Semantics complete; 917 vs 926 bytes. Multiplying the spring length by the parenthesized normalized compression
byte matches the target's x87 multiply order. Open: scheduling of body copies (the original loads Car+0x24 late)
and the hit-array induction pointer (original: Car+0x1e0c + n*12).
Tried 2026-10-30 night: handbrake/steerSet/steer/gear/rpm volatile barriers, hn=&hitNormal[0][2] induction pointer (hn-2/hn+18/hn+30 args; grows to 939 bytes with extra spill slots); no gain over 74 insns differ, original also stores tyre in a local and tests the call result with the else arm first.
Tried 2026-10-31 re-pass: inverted if(!hit){active=0}else{...} (-4 bytes) plus volatile steerSet store last (74->73); 10 further variants (steerSet/gear/rpm order, volatile handbrake, block temps, idx volatile, inline tyre) gave no gain; remaining diff is the original's late Car+0x24 body-copy load and Car+0x1e0c+n*12 induction pointers, not a small scheduling slip.

Moved from the source on 2026-12-25 (iteration 361); an unused helper, no caller left.

```cpp
static inline void CopyVector(float* to, const float* from)
{
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
}
```

Moved from the source on 2026-12-25 (iteration 361); a comment that no longer describes the code:

```cpp
// Hit normal is copied by an inline CopyVector helper, the wheel position by the Vec3 copy constructor then
```

Moved from the source on 2026-12-25 (iteration 361); a comment that no longer describes the code:

```cpp
via inline accessors (Controls, Drive)
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline Drivetrain* Drive(Car* car)
static __forceinline void CopyVector(float* to, const float* from)
// control stores stay in source order via inline accessors (Controls, Drive), rpm/gear read into locals rpm first;
```

## 2026-12-28 (iteration 364): `Car::SetState` 0x4658a0

The roughness comes through Stage::Roughness (also in PlaceAt and UpdateWheelContact) and the controls through SetThrottle, SetHandbrake and SetSteering. Drive() stays
tagged: setters for clutch, gear and engine speed are exact too, but all three are needed (without one 24 to 129 bytes differ) and gear and engine speed have no other user.

2026-12-28 (iteration 365): `Car::SetState` 0x4658a0: Drivetrain::SetClutch, SetGear and SetEngineSpeed (was the accessor Drive()). All three are still tagged.

## 2026-12-28 (audit of the replaced tags)

0x4658a0: the locals `rpm` and `gear` are gone; exact.

## Notes moved from the source (2027-01-01)

### Car::SetState (0x4658a0)

The wheel position is copied by the Vec3 copy constructor, then
`local.y -= ...`;
the control stores stay in source order through the setters of the drivetrain, rpm/gear read into locals rpm first;
the 13 body dwords are in plain packet order (rotation words through local `b`, position/velocities through
body).

## 0x4658a0 `Car::SetState`: compared with the 1.00 build

2027-01-02: 1.00 has the store order that SetGear and SetEngineSpeed give (91 lines off, 128 with plain stores).

## Car::SetState 0x4658a0, 2027-01-02 (tag kept)

Plain gear 80 bytes, plain engine speed 24, both 155, in the other order 143.
