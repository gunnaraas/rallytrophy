# Attempt history: src/replay_files.cpp (formerly src/unk_403c90.cpp)

## ReplayFiles::Load 0x403ca0 (exact since 2026-12-23, iteration 322)

Moved unchanged from the comment above the function.

```
// Calling convention (thiscall on the header, bool result), object sizes, constructor arguments, the PathText
// 2026-11-16: `double t = rec.r.a2c; car->unk1a20 = (float)t;` gives the original's fld/fstp copy, but the int copies then rotate registers (edx for eax), 22 insns. The mov esi,eax placement (car bound before the Read pushes) is the real blocker; ~65 car-form variants leave it.
// string calls and block order follow the target. Direct singleton field stores before taking the `race` alias
// improve the object comparison (158 differing bytes vs. 589 in the prior form), but the frame remains four
// bytes smaller and the target's shared failure cleanup calls out-of-line _Tidy(true) (here expanded inline).
// Tried 2026-10-30 night: record is {int hdr; CarRecord} (0x1d4 read, ReadSetup gets +4), global store order, cars/decl-order/pragma/early-return variants; still differs: name sits 4 bytes higher (target's cars/new temp is above PathText), fld/fstp float copy, failure-path out-of-line _Tidy(true).
// Tried 2026-10-31 re-pass: hoisting cars/f/race/i/num/magic/has/new-temp locals above PathText, nf/nc temp-var forms, volatile cars: the new-temp slot stays at [esp+0x1c] below name (target [esp+0x2c] above it), all unchanged at 79 diff lines; volatile forms worse (164-205); 9 other diffs (fld/fstp float copy, failure-path _Tidy) untouched; too far (>10 insns) for permute.
// 2026-11-16 round 23: ~35 variants, none better (39 insns/100 bytes). FSet(float&,float) forceinline gives the fld/fstp but reorders loads (51 insns); a PathText twin with ~Tidy(true) matches the failure exit but then the success exit is out of line too (1100 bytes, 44 insns; explicit Free(true) first: 1150); Bal(1) padding, early returns, ok-flag single exit, new-expression if/else forms: no effect or worse.
// 2026-11-16 round 27 (exit study): the failure exit now calls _Tidy(true) out of line and the success exit expands it, as the target
// (39 -> 10 insns, 100 -> 27 bytes, size equal). Needed: two plain `return false` exits (the failure exit textually first), ReplayPath (twin
// with an inline _Tidy), ten discarded Bal() calls before the success cleanup. Left: `mov esi,eax` placement after the Read pushes in the
// car loop and the fld/fstp float copy.
// 2026-11-16 round 27b: ~55 more variants, none better (10 insns). A float temp (`float q = rec.r.a2c; car->unk1a20 = q;`) gives the fld/fstp but shifts register choice (22 insns); car as t/car copy, if/else, hoisted car, const car, casts, Read(&rec.r), rec/car order, reorder.py: `mov esi,eax` stays before the Read pushes.
// 2026-11-16 F10: inline helpers (Pick(car) after Read, SetCar, CopyF/CopyI/CopyD for the a2c and a20 copies): 8 variants, car helpers 10 insns unchanged (compiler still hoists mov esi,eax), CopyF(float&,const float&) stays mov/mov, CopyD(double) gives fld/fstp but 22 insns.
// 2026-11-16 F13: group helpers (PickCar ternary, ReadRec/ReadCar/ReadGroup Read+ReadSetup, CopyRec field copies, PickInto out-param, New0/NewD arms), all 2^3 combinations + ~12 more: 10 insns unchanged, mov esi,eax still hoisted.
// 2026-11-18: real std::string members tried, no gain: RpStd derived local with real ctor/append (1162-1075 bytes at every N 0..20, 744+ differing; real ctor calls assign out of line 0x404ba0 where the target expands Grow/memcpy/Eos); real append(s) via cast twin for the two AppendCall sites (N>=10-11 gives the identical 1117 bytes/27 differing, no change).
// 2026-12-04 (rung 10): the late `mov esi,eax` is a register-choice effect, not a source position: VC6's post-RA scheduler sinks the copy to the call whenever the Read's `lea` does not reuse eax (ReadLight 0x4b16eb shows the same sink). With `float d = rec.r.a2c; car->unk1a20 = d;` plus ONE extra scratch temp at the loop top (probe `DAT_probe = DAT_probe2;` before the ternary, or between `race` and `cars`), every byte except the probe matches: lea ecx/edx, copy sunk, fld/fstp, all later registers. So the original allocated one more scratch register there with no surviving instruction. Not found in ~600 compiles: prelude orders with/without temps (400 random), typed header view with bool/BYTE flags (identical code), `new ReplayCar(i + 1, 0)` (VC6 folds i+1 to 1 in the i==0 arm, identical code), first/human flags, index copies, loop forms (do/while, count+1 bounds, ++i), if/else, chained/out-param/member-inline car forms (also in a mini bench). No 1.00 witness (replay code is new in 1.01). Kept the 27-byte form.
// 2026-12-08 (rung 1, ~60 compiles): LoadRelay-style scoping did not move the car copy: blocks around rec/has/body/g, j/has/body/rec/car hoists, car declared outside the loop, ctor arms as if/else with temps or swapped/negated tests, CarRecord* rp alias, dead locals (hdr, float, car, f, race copies; all eliminated early), `int a`/`float d` copy temps: all stay 44 diff lines (float d) or worse; `mov esi,eax` still hoisted before the Read pushes and lea takes eax.
// 2026-12-08 (rung 1, y2, ~17 compiles): loop-top pointer locals (body/g/gd, race/file/this copies, first flag), void*/placement-new car forms, per-arm temps, i/cars locals, null-checks: all stay 27 (no float d) or 38 (float d); the extra scratch register before the Read lea is still unfound.
// 2026-12-09 (rung 7, types, ~20 compiles): the car is a Player (ReadSetup = Player::FUN_00490fb0(name), 0x1a88 bytes, unk1a20 is the float distance, as in SaveReplay's rec.d); file-local twin already mirrors its members. Tested: File::Read returning int like the real File (rallytrophy.h), ReplayCar with a dtor, ctor args (int)"dummy"/default arg, const CarRecord& alias, ReadSetup(const char*), sizeof rec, `int t` loop temps (the 44d260 idiom), unsigned/short/<= loop forms (size moves 1115-1119, 166+ differing), if/else car, double temp: all identical to the 27-byte form (insdiff 16) or worse (double: 38/48). Real unk_481390.h cannot be included (NetRace/CarBody/TextRenderer redefinitions). No type hypothesis changes eax liveness at the Read lea; lead stays the unfound scratch register.
// 2026-12-08 steering cleanup (merge): the discarded Bal() inline-budget ballast calls removed (dummy statements in a non-exact function, LOOP.md rule; same ruling as 2026-12-06): 1117/27 -> 1177/830 (built/differing). The ballast stood in for inline expansions the original spends here and we lack (NOTES 'VC6 inline budget': spent from the end backwards); finding those real inline sites (hand-expanded STL, inline accessors/ctors) is the lead, and the ballast count is the measure of how many are missing.
// 2026-12-08 (inline sites, iteration 84): the ten Bal() were real inline expansions the original spends: ReadInt(magic1/magic2/has), car->Body(), CloseReplay(f) at both exits, ReplayFile::ReadArray at the three ghost arrays, CarBody::Track()/Log(): 1177/830 -> 1117/27 (back to the ballast result, no dummies). Header field reads must stay raw (HI/HB accessors reorder the loads); indexed Count(k)/Data(k) accessors reload and grow the code.
// 2026-12-08 (rung 1, n2, ~30 compiles): float accessors (`CarRecord::A2c()`, `ReplayCar::SetRate(float)` forceinline) give fld/fstp like `float d` but stay at 38 with the hoisted `mov esi,eax`; accessor `this` temps for a20/a24, struct Rec with R()/All() helpers (size 1122+, 400+ differing), negated ternary (65), rec declared after car, ++i, sz local, race inside the loop: no gain; kept the 27-byte form.
// 2026-12-09 (rung 9): no 1.00 witness exists. The 1.00 exe has no "savegame/replay" or "dummy" string (only savegame/rally, savegame/arcade, replay/demo.ini), so the replay save/load code is new in 1.01 and v100 "none" is correct; no compiles spent, source unchanged.
// 2026-12-13 (iteration 126, rung 3b, ~40 compiles): levers (i)/(j): folded second reads of car/f, car/f as references, race read directly from the global (18-35 insns), rec hoisted before the loop or after race, car/cars declaration order, float d (48), dead scratch locals at the loop top (int/ptr/unsigned/const), (void)d / d reassigned: all stay at 16 insns/27 bytes (or worse); the late `mov esi,eax` and the fld/fstp copy are unchanged. Source unchanged.
// 2026-12-13 (iteration 128, rung 3b, ~55 compiles): lever (l)/(k): int copies of a20/a24/a28/a1c0/a1c4/id/a1cc (every subset, with and without float d) after ReadSetup: 34-50 insns or worse; dead int temps before the Read (i, cars, f, race, this, j, 0x1d4 size, car-as-int) are eliminated, identical 16 insns; copies before the Read of rec fields: 48; volatile stores as barriers on a20/a24/a28/id/a2c dst (with and without float d): 16 (no change) or 46; volatile z temps: 1125 bytes. Source unchanged; mov esi,eax still hoisted, fld/fstp copy still missing.
// 2026-12-13 (iteration 141, rung 3b, ~63 compiles): car forms (void* ternary, switch, Read before new, null-check return, first flag) 16-40 insns; with `float d` (48 baseline) one dead initialised scratch local (int/float/double/ptr of i, 0, f, this, race, cars, &rec, rec fields, car, sizeof) at three positions (before new, before Read, before ReadSetup): none below 48, none below 16 without float d. Source unchanged; the hidden scratch register is still unfound.
// 2026-12-15 (iteration 228, rung 1, ~29 compiles): still 1117/27 (38 with float d). Probe re-measured with float d: the global load/store probe fixes the rest only at the loop top or between race and cars; after f->Read(this, 0x70) 58 insns, after the loop 34, before FileExists / after the File open 62-65, so it is an interference tie at the loop entry, not a temp count. No change (27, or 38 with float d): forceinline CurRace()/CarCount(this) for race/cars (alone and both); ReadRecord/ReadCar helpers (inline and forceinline); a named record struct with an inline ReadFrom(File*); class-level ReplayCar edits: ~ReplayCar() declared (Player's dtor 0x490ee0), ReplayCar(int) with (int)"dummy" (the real Player(int) 0x490b90), inline class operator new/delete; separate j/k block counters. Worse: loop test re-reading otherPlayers + 1 (1119/554), memcpy for the two int blocks (1095/422).
// 2026-12-17 (iteration 251, 2 compiles): 0x1d4 is the Read size of the car record ({int hdr; CarRecord} = sizeof 0x1d4), not a second object: the original diff is the same late `mov esi,eax`. New forms: rec/j declared before car (27, same), if/else arms with `!= 0` first (54). No change.
// 2026-12-22 (iteration 297, ~17 compiles, nothing kept): scratch-register ROTATION finding. With `float d` the loop block's scratch registers are the original's shifted back by one (ours lea eax / lea ecx / mov edx after the Reads, original ecx / edx / eax), and the `mov esi,eax` placement follows: a probe `g1 = g2;` at the loop top fixes the block (one more scratch allocation), the same probe right after the ternary does not. `RaceMode* race = DAT_00501450; race->unk28 = rally; race->unk2c = t2c;` (header or before Read(this)) sinks `mov esi,eax` to the call as in the original, but race then takes edi for the whole loop and the block rotates by two (edx / eax / ecx; 1118 B / 525). No change at 38 (float d): header temps t6e / t2c inlined (78 / 42), race declared after cars, `!i ?`, a p0 copy of the car. Lead stays: one natural scratch value at the loop top / preheader that leaves no instruction.
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline void ReadInt(File* f, int& v) { f->Read(&v, 4); }
static __forceinline void ReadArray(File* f, float*& dst, int n)  // allocate n floats and read them
```

## Notes moved from the source (2027-01-01)

### ReplayFiles::ReplayFiles, 0x403c90

The empty constructor stands in front of the class's first function.

### the helpers ReadInt and ReadArray

The two helpers are free functions (File gains no member for them: header-count effect).

### ReplayFiles::SaveReplay, 0x404100

Exact only because this file also holds the TU's earlier functions: VC6 clones the epilogue at the dec-refcount
arm of the
inlined string dtor in the first function emitted of a TU, so do not split this into a file of its own.

### ReplayFiles::SaveChamp, 0x4042c0

The rally and stage are read through accessors (two more inline call sites in the budget).

### ReplayFiles::WriteState, 0x4047c0

Player's accessor: its result is copied as a float, as in SaveGame::SaveStats.
