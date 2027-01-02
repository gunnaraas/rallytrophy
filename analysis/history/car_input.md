# Attempt history: src/car_input.cpp (formerly src/unk_458700.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x458b30 `void CarInput::FUN_00458b30(Car* carPtr, int dtMs, int flag)`

Was: NONMATCHING (1394 vs 1393 bytes, timer block: dtMs reloaded, steered with a volatile dtMs read and an address-taken fireA). Tried 2026-10-30 night: 200->111 insns via float-ramp-rate externs (K on left), `unk0` (not button24) gate for the gear path (behaviour fix), fireA address-taken to keep bools in memory, stack-copy of throttle/handbrake; still differs: x87 sum order of the 0.3/0.2 terms, fld/fstp float copies (feedback, spring x), bool store order, Spring helper/bool-order variants and Spring forceinline made it worse. Re-pass 2026-11-01: 111->104 via volatile dtMs reads in the timer subtracts, chained 0.3/0.2 sum (matches asm order), and a fresh car->f1c910 reload for the feedback store (matches). Still differs: timer bool-store order/dtMs single load, x/y float copies via fld/fstp (volatile, dtMs-slot reference, +0.0f tried), frame 4 bytes bigger.
Pass 2026-11-13: 104->65 insns (1379->1394 bytes vs 1393): `(0, v)` comma copies for spring x/y and steerAnalog-style float copies via fld/fstp, own float temp for the rumble level, FloatToInt for rumble, period via a temp int; only the timer block (single dtMs load, bool stores after the cmp) still differs.
The p2 blend uses the inline-asm FloatToInt as in the original (225 -> 201 differing instructions).
Pass 2026-11-15 (no change, 65 insns): dtMs single-load attempts all failed: any plain/CSE second use of dtMs (plain, local d, &dtMs ptr, timerB - (timerA - a), -= forms, volatile top use) makes dtMs/car swap registers (car leaves ebx, bools enregistered) = 216 insns; both-volatile gives two loads; b-first or a/b swaps reorder loads.
Pass 2026-12-03 (overnight, size gap 1394 vs 1393, no change, ~35 cycles): the only hunk is the timer prologue (original: dtMs in ecx used for both subtracts, `mov ecx,edx` copy of b; ours reloads dtMs into edx = +1 byte). Tried: a/b computed first then bools, -= forms, local dtMs copy, chained `timerB = b = ...`, copy of b, volatile on the second use, forceinline per-timer helpers (single dtMs load but timerB reloaded after the timerA store, 1387-1389 bytes), a two-timer helper (car/dtMs register swap, 159-216 insns), pointer helpers, helper call order swaps. Every non-volatile direct form swaps car out of ebx. Follow-up (~11 more): int* view of timerA/timerB (tm[0], tm[1]), loop over the pair, const dt copy, helpers returning the new value, split orders: same 1389/1394/1396 results, never 1393.
2026-12-05 rung 10: exact (985 -> 0 differing bytes, ~45 compiles). The three raw `__asm { fld tmp; fistp x }` blocks in
the body were FloatToInt() calls: inline asm written directly in the function changed VC6's global register choice
(car out of ebx) as soon as dtMs was loaded once; with the helper the plain `timerA -= dtMs; timerB -= dtMs;` form and
in-block bools give the original, so the volatile dtMs read and the `bool* pa = &fireA` pad are gone.

## 0x458b30 `void CarInput::Update(Car* car, int dtMs, int flag)`, 2026-12-25 (iteration 361)

Until iteration 361 three values were copied with a comma expression:

```
            // fakematch: 2026-12-25 (iteration 359, untagged until now): the comma makes the value a copy of its own; without it 776 of 1393 bytes differ and 3 are missing.
            float x = (0, car->spring[1].length);
            float lateral = (car->spring[1].rest - x) * car->spring[1].springConst;
            if (BITS(x) < BITS(car->spring[1].limit)) {
                lateral += (car->spring[1].limit - x) * car->spring[1].bumperConst;
            }
            // fakematch: 2026-12-25 (iteration 359, untagged until now): the comma makes the value a copy of its own; without it 726 of 1393 bytes differ and 3 are missing.
            float y = (0, car->spring[0].length);
            float lateral2 = (car->spring[0].rest - y) * car->spring[0].springConst;
            if (BITS(y) < BITS(car->spring[0].limit)) {
                lateral2 += (car->spring[0].limit - y) * car->spring[0].bumperConst;
            }
        // fakematch: 2026-12-25 (iteration 359, untagged until now): the comma makes the value a copy of its own; without it 22 of 1393 bytes differ.
        car->steerAnalog = (0, steering);
        car->analog = 1;
```

What was missing is a value of its own for each, as an inlined accessor or an argument gives: CarSpring::Length() and Car::SetSteering(). Length() is exact only with the bits
read through `FloatBits(const float&)` (as trace_ray.cpp has it): 132 insdiff lines with the macro on the local, 138 with a by-value FloatBits. The copies `th` and `hb` of the
throttle and the handbrake went the same way (SetThrottle, SetHandbrake; plain member copies 20 lines), and `Car* car = carPtr` was not needed.

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
        const Vec3& velocity = carPtr->body->vel;
        if (velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z < 100.0f) {
```

## 2026-12-28 (iteration 364): `CarInput::Update` 0x458b30

`lim` and `l2` stood for two reads through an accessor: `if (MaxStrength(car) > feedback) feedback = MaxStrength(car);`. A reference accessor or a maximum helper is not exact.

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x458820: "deinit inputdevice", "deinit ok"

## Notes moved from the source (2027-01-01)

### CarInput::Update, 0x458b30

The FloatToInt() helper must be used (not raw __asm fld/fistp blocks): inline asm in the body changes VC6's register
choice (car leaves ebx); use plain `timerA -= dtMs; timerB -= dtMs;` with the bools in-block.

## 0x458b30 `CarInput::Update`: compared with the 1.00 build

2027-01-02: The 1.00 source has no Start() calls after Poll, and `if (step) ShiftTo(step); if (gearRequest != -10) ShiftTo(gearRequest);`. Same code; the member instead of the accessor is 6 lines off, two stores instead of SetSteering 8.
## 2027-01-02: CarInput::Update 0x458b30

MaxStrength(car) > feedback: a macro maximum `a > b ? a : b` is the nearest without the accessor, 7 bytes (the pop of the x87 stack comes after the test). 180 forms, none exact.

## CarInput::Update 0x458b30, 2027-01-02 (tags kept)

SetSteering as two stores 22 or 15 bytes; `car->maxStrength` read directly 991 (1389 bytes for 1393).

## Update 0x458b30, 2027-01-02: nothing replaced

216 forms without MaxStrength(). A local for the new feedback, stored before the limits are applied, leaves 19 bytes; all others 968 or more.
