# Attempt history: src/car_sounds.cpp (formerly src/unk_4666a0.cpp)

Moved verbatim from the source comments of functions that are now exact.

## 0x467440 `void Car::FUN_00467440(float dt)` (per-frame sound update)

Same size (4039) but 950 bytes differ: register choices (ebx/edi swaps, edx/ecx for the pointer temps), the best-surface
search keeps `best` in memory where the original has it in edi, the wheel sum loop uses fxch+fadd instead of fld+faddp,
and the x*x+y*y+z*z order of the second speed block. Not resolved after ~35 variants.
Tried 2026-10-30 night: 26 try_variants (local decl order of rpm/volume/i/fade, fade via temps/volatile, rpm split, wheel-sum forms, best/bestId order); all 283-299 insns, none improve; rpm slot is -0x1c in the original vs -0x14 here and the fade[0] store follows the next call's this-load, which no declaration shuffle changed.
Tried 2026-11-01 re-pass: SURFACE_BLOCK entry/sample hoisted to function-scope locals (fixes the rpm slot -0x1c, 284->249 insns); ~45 more variants (hoisted ints, decl order of i/volume/rpm/Vec3 positions, float q=0 for sum68, best at function scope) did not help; still differs: loop-index/float-temp slot swap in the engine loops, enginePos/exhaustPos slots, `xor edi,edi` before the local test, wheel-sum fxch pattern.
Round 16 (2026-11-15): wheel sums accumulate (double)w->v64/v6c/v70 (fld+faddp form), nIds hoisted so the local test is `local != nIds` (xor edi,edi; cmp ecx,edi); 183 -> 175 insns differ. Tried ~40 variants (zero var, best/bestId hoists, k loop counters, sum decl orders): loop-index/float-temp slot swap (-0x20/-0x24) still unmoved.
2026-12-05 (asm->inline-helper sweep): both TRANSFORM_ADD blocks as X87XformT with direct arguments: 1624 -> 1655 bytes, insdiff 51 -> 425. Not kept.
2026-12-06 (rung 10, ~55 compiles): a named `zero` for the local test and for nIds/best inside the block puts the nIds spill after the je as in the original (49 -> 47 normalised hunks; bytes 1624 -> 1627, offsets only). Not kept: sum68 declared first gives the original `mov [m],0` + fld [m] (t5, 4040 bytes); sum64 as double drops its fxch but B/C keep it (original floats have none); decl order of enginePos/exhaustPos, Vec3[2], per-loop counters, `edx->eax` chain forms (int/float/volatile temps) and x/volume split forms in SURFACE_BLOCK all leave the -0x20/-0x24 and enginePos -0x60/-0x54 slot orders and the pop-before-push order unchanged.
2026-12-06 merge review: the `int zero = 0; ... int nIds = zero;` change above was NOT kept (a zero-holder local is steering, and it cost 3 bytes: 1624 -> 1627).
2026-12-08 (rung 2, ~48 compiles, no gain, 4036/1624 kept): the 3 missing bytes = +2 `mov eax,edx` copy in the cockpit viewOffset store (chain order, int temp, block temp, readback all compile the same) +3 speed-block-2 z load (orig `fld [eax+0x1d4]` before `add eax,0x1cc`, ours add first; arg-order helpers, (ref,z), (ptr,z), (body*) forms all give disp32 loads without the add) -2 net in the wheel sums (orig has no fxch: -6 bytes ours; sum68 first gives the orig `mov [m],0`+`fld [m]` but at slot -0x24 and after the fst, 4040). Sum forms (+=, commuted, AddTo helper, (float)(double), temps) keep the 3 fxch; double sums drop them (4030) but change the homes to qword.
2026-12-08 (rung 2, second pass, ~25 compiles, no gain, 4036/1624 kept): speed-block-2 z via body (disp32 before the add) with y/x off a pointer variable: pointer used 4x non-volatile, volatile y/x loads, member call on a file-local Vec3 subclass with z passed in, z by reference, and a function-scope `const Vec3* vel` shared with block 0's Length(). All give the original's z load but NO `add eax,0x1cc` (y/x become [eax+0x1d0]/[eax+0x1cc], 4045 bytes, +3 each load); the shared function-scope pointer hoists into edi (4050-4061). Wheel-sum fxch lever not re-tried.
2026-12-08 (rung 10, ~85 compiles, EXACT 4036/1624 -> 4039/0): viewOffset is a float and the cockpit stores are two braced reads (`mov eax,edx` copy); block 1 pointer order as block 2; the second speed length is a member `(y*y + z*z) + x*x` on SoundVelocity (z disp32 before `add eax,0x1cc`, as Length()); sum68 declared first + loaded temps for the other three wheel sums (fakematch, no fxch); nIds declared inside the `if (local)` block before best (zero register, store after the je); the averages overwrite the sums (`sum6c *= inv`) and FloatToInt(f * volume) without the reassignment, which fixed every slot and the pop-before-push order; the engine/exhaust Vec3 slot tie follows the variable NAMES (enginePos/exhaustPos, pos0/pos1 swap; engine/exhaust, engineAt/exhaustAt match).

## 0x4666a0 `void Car::InitSounds()`

Tried 2026-10-30 night: store order/split, comma-in-arg, stores before SetVolume, volatile loop/priority stores (162->154 bytes only, kept out); the loop-byte store sinks between the two float pushes in the original but lands before or after both here.
Tried 2026-10-31 re-pass: permute.py -r 40 (best stayed 13 insns, 156 bytes; no MATCH), comma-in-arg on the loop store (store order flips, still after both pushes); first loop store still lands after the two float pushes in INIT_SLOT/crash SetRange blocks.
Tried 2026-11-16 (round 22, ~35 variants, no gain: 162 bytes / 13 insns): comma-in-arg on either/both stores, comma in the this expression, inline float/this helpers that store and return, SoundSource&/* locals (change size), stores moved around SetVolume/priority/surface, bool local. The orig's push;store;push;mov ecx;store interleave occurs in our first loop (this = lea ecx,[edi-9]) but never in slot/crash blocks (this = mov ecx,ebp): scheduler places the stores last there whatever the source order.
Tried 2026-11-16 (round 23): full flag-store helpers, split flag helpers and whole slot/crash init helpers; baseline remains best (162 bytes / 13 insns), full init is worse (525 bytes / 78 insns).
2026-11-18: ~12 compiles, none beat 162 bytes: flag+SetRange helper (2331 B), SlotTail helper (2331), local SoundSource* (2316), comma stores in this/arg (162 identical), SetRange helper (162 identical), flag stores around SetVolume/SetRange (218-276 worse). VC6 sinks esi-based stores to just before the next call; helpers that take a pointer turn them into ebp-relative stores right after the call.
Same size (2361) and instruction stream; only the scheduling of the is3D/loop byte stores differs in the
six SetRange blocks of the slot and crash sources (the original places the first store between the two
float pushes, this build after them). The first loop, strings, EH states and registers all match.
2026-12-05 (rung 10, dead-log pass): DEBUG_LOG("audioinit") first (1.00 position): no byte changes (162); plain std::string (dir + name, std::string name) with the log inlines operator+ everywhere (3314 bytes): not kept.
2026-12-08 (rung 10, ~15 compiles, EXACT 162 -> 0, no steering): standalone /FAs probes showed VC6 sinks the flag stores below the SetRange pushes when the slot is addressed by a constant or a pointer, but interleaves them (push; store; push; mov ecx; store) when it is indexed by an int (v->slot[k], k a parameter of an inline helper or a local); InitSlot/InitCrash take the index.

Moved from the source on 2026-12-25 (iteration 361); LengthSquared removed, Vec3::SquaredLength() (same bytes)

```cpp
static inline float LengthSquared(const Vec3& v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
        if (LengthSquared(d) < 100.0f) {
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
    const Vec3* pos = &body->position;
// ----
        Vec3 d(*pos);
```

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x4666a0: "audioinit"
- 0x466fe0: "audiodeinit"
- 0x4670c0: "audiostart", "set volumes", "add engine sounds", "play", "dummy samples", "add surface sounds", "start sounds", "audio start ok"
- 0x467440: "pending: %i"

## Notes moved from the source (2027-01-01)

### SoundVelocity

```
// LEAD (2026-12-25, iteration 355): Vec3::Length() here is 6 of 4039 bytes off in Car::UpdateSounds (the order of the sum).
```

### InitSlot

```
// addressed by index: through a slot pointer VC6 sinks the flag stores below the SetRange pushes.
// fakematch: 2026-12-24 (iteration 341): the sources go in as a view of the Car plus an index. With a SoundSource reference as the parameter the
// is3D / loop stores sink below the SetRange pushes (InitSounds 2289 of 2361 bytes, 503 differ; pointer to the first element: 491 differ).
```

### Car::InitSounds 0x4666a0

```
// Exact, no steering: the slot/crash sources are set up through InitSlot/InitCrash with an int index, which makes
// VC6 interleave the is3D/loop byte stores with the SetRange argument pushes as the original does (a constant
// element address or a pointer local sinks them below the pushes).
// History: analysis/history/car_sounds.md
```

### Car::UpdateSounds 0x467440

```
// Exact: viewOffset is a float read twice in the cockpit branch, the second speed uses SoundVelocity::LengthYZX
// ((y*y + z*z) + x*x as a member, z read before the pointer add), the averages overwrite the sums, the world
// positions are named engine/exhaust (VC6 breaks their slot tie by name).
```

## Car::UpdateSounds 0x467440, 2027-01-01

`body->vel.Length()` and `(float)sqrt(body->vel.SquaredLength())` differ in 6 bytes, also with SoundSlot members in car.h. InitSounds and the other functions of the
file are exact with those members.
A random search from the plain form: 11,280 forms, none exact.

## 0x4666a0 `Car::InitSounds`: compared with the 1.00 build

2027-01-02: The 1.00 source is ours with Config::Load of two arguments and real log calls; same code. InitSlot with a SoundSource reference is 65 lines off there too.
## 2027-01-02: Car::UpdateSounds 0x467440 with Vec3::Length()

`struct SoundVelocity : Vec3 { float LengthYZX() const { return (float)sqrt((y * y + z * z) + x * x); } };` and the cast of body->vel are gone. The order of the three squares
follows the numbers of the compiler's shared temporaries, which wrap at 1024, and so the number of shared expressions before the call. With body->vel.Length() the function
is exact when the queue entries, sound sources, layers and wheels are written out (no `q`, `src`, `layer`, `w`) and the first loop has its own `i`. Each of the five alone
brings the 6 bytes back. Exact: 48 of 2,304 combinations of eight such choices. That is a choice of names, so one tag stays. No other member or order was needed.

## Car::InitSounds 0x4666a0, 2027-01-02 (tag kept)

Without InitSlot and InitCrash, the five slots and three crash sources written out: 55 bytes, the place of the priorityClass stores. Exact with an inline `SoundSource::SetPriority(unsigned)` for
them, also with SoundSlot members in car.h. InitCrash alone can go. Not applied: only this function needs that setter, so it would carry the tag.

## 2027-01-02: SoundSlot members

The five sources of the surface loops are SoundSlot members of Car now (were SoundSource and SampleHolder pairs, read as slots through a cast in `Slot(int)`, tagged in car.h). `Slot(int)`
counts from `slot0`; InitSounds still goes through InitSlot and InitCrash.
UpdateSounds 0x467440: the shared expressions in front of the speed are others now, so it is exact with the layers and the wheels named (`layer`, `w`) and the queue entries and the slots written out. Of 64
combinations of six such choices only that one is exact; the others leave 6 bytes or more. The tag stays.
## InitSounds 0x4666a0, 2027-01-02: nothing replaced

With plain stores 55 bytes at best, with SoundSlot and SoundSource references 442. An inline SoundSource::SetPriority is exact, but only moves the tag.
