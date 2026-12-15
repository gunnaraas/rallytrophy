# Car unification plan (iteration 206 lead, 2026-12-15)

Goal: one `class Car` for the car object (0x1f30c bytes): the full layout of `CarObject` (include/unk_45e480.h) plus
the methods of `Car` (include/unk_481390.h), declared once; the file-local car views go afterwards, file by file.

Headline result: **the switch itself is codegen-neutral where it compiles.** A merged probe (CarObject renamed `Car`,
old Car's methods merged into it, unk_481390.h reduced to `class Car;`) gave, in a full run, every compiled TU exact
(MATCH 1818, and the 206 DIFF are exactly the marked functions of the 6 TUs that did not compile), all four
declaration-count reactors exact, and the constructor's NONMATCHING numbers unchanged (13661 built / 8622 differing,
as before). **The biggest blocker is not codegen but header collisions**: a single Car definition means every Car
user includes unk_45e480.h and its whole member-type header set, and 12 of the 28 user TUs that do not include it
today collide with it (duplicate FloatToInt, two RawVec3, two ModelObject classes, NameString/TyreSurface `#define`
renames, two CrossProduct declarations, an include-order dependency). Those are separate, small hygiene steps
(step 3 below); three of them (FloatToInt, RawVec3, include order) were applied in the probe and were neutral.

Budget used: ~48 single-file match compiles, 2 full match runs, 3 syntax-only (`cl /Zs`) sweeps. WS restored to the
main-repo state afterwards (no file except this one differs).

## 1. Member diff, Car (unk_481390.h) vs CarObject (unk_45e480.h)

Generated, not hand-written: the data members of both class bodies are extracted by regex, a scratch TU
(`#include "unk_45e480.h"`, `int offs_Car[] = { offsetof(Car, m), sizeof(((Car*)0)->m), ... }`, same for CarObject)
is compiled with `cl /c /FAs`, and the offsets/sizes are read back from the `DD` lines of the listing; each named Car
member is matched against the CarObject members overlapping its byte range. Car: 51 data members (23 named, 5 in the
anonymous setup union, 23 BYTE pads), CarObject: 318; both sizes 0x1f30c. Every CarObject member not listed below sits
over Car BYTE padding (no conflict).

| offset | size | Car name | Car type | CarObject member(s) | status | resolution |
|---|---|---|---|---|---|---|
| 0x0 | 0x14 | setup (+ unk0..unk10 union) | CarSetup | int[5] setup | type | one `CarSetup setup` (CarObject users write `setup.value[i]`: 13 sites in unk_45e480.cpp, 13 in unk_45ad10.cpp) or keep `int setup[5]` and rewrite `unk0..unk10` (unk_445e80.cpp 621-625, unk_481390.cpp 1006-1010) and `setup.value[]` (unk_46bb90.cpp 76, unk_4856e0.cpp 2492-2497); probe used int[5]: neutral |
| 0x18 | 0x4 | steerRange | float | float lockLeft | name | lockLeft (unk_49b8e0.cpp 665); measured neutral |
| 0x1c | 0x4 | steerRange2 | float | float lockRight | name | lockRight; measured neutral |
| 0x24 | 0x4 | body | CarBody* | PolyObject* body | type | `CarBody* body` (users unk_46c2c0, 4807d0, 481390, 4856e0, 48f130, 491fb0, 49b8e0 x35, 49fee0 x21 read CarBody members); ctor needs `body = (CarBody*)bo` (BodyObject view of ctor 0x41bab0) and GlowObject's parent parameter as CarBody*; `delete body` stays `push 1; call [vtable+0]` (ModelBase's virtual dtor is slot 0). Measured: unk_45e480.cpp 22/22 + 2 NM, numbers unchanged |
| 0x2c0 | 0xcc0 | wheels[4] | CarWheel (stride 0x330) | Wheel wheel[4] @0x28 (+ spring, drivetrain) | overlap | CarWheel is Wheel+0x298 (active 0x298, touching 0x29c, value 0x300: Wheel already has these names). unk_49b8e0.cpp 1305-1357: `Wheel* wheel = &car->wheel[i]`; measured neutral (full run) |
| 0xf80 | 0x4 | clutch | float | Drivetrain drivetrain @0xdb8 | overlap | `drivetrain.clutch` (Drivetrain+0x1c8); unk_490950.cpp 717 (not compiled in the probe: ModelObject collision) |
| 0xff4..0x1008 | 6x4 | viewOffset, unkff8, unkffc, unk1000, unk1004, unk1008 | int | RawVec3 interiorLoc @0xff4, bumperLoc @0x1000 | overlap + type | interiorLoc.x/y/z, bumperLoc.x/y/z; the globals DAT_00508db4/db8/dbc and DAT_00508d94/d98/d9c become `extern float` (unk_491fb0.cpp 21-22, 144-149, 285-290). Measured: float copies compile to the same moves (unk_491fb0 exact) |
| 0x100c | 0x328 | unk100c (BYTE pad passed to ViewManager::FUN_00458150) | BYTE[] | RawVec3 hoodLoc @0x100c | overlap | `&car->hoodLoc` (unk_491fb0.cpp 151, 294); measured neutral |
| 0x1334 | 0x4 | skipInput | int | int skipInput | same | |
| 0x1338 | 0x4 | throttle | float | float throttle | same | |
| 0x1340 | 0x4 | handbrake | float | float handbrake | same | |
| 0x134c | 0x4 | steerAnalog | int | float steerAnalog | type | float (iteration 205 evidence). unk_49b8e0.cpp 642 `*(float*)&car->steerAnalog = value` -> `car->steerAnalog = value`; unk_490950.cpp 716 `c->steerAnalog = *(int*)&v4` -> `= v4`; 312 `= 0` stays. Measured neutral (unk_490950 + unk_49b8e0 exact) |
| 0x1350 | 0x1 | analog | BYTE | BYTE analog | same | |
| 0x142c | 0x4 | airborne | int | int airborne | same | |
| 0x14f8 | 0x4 | contact | int | CarStageRef blk14e8 (.applied) | overlap | `blk14e8.applied` (unk_481390.cpp 441, unk_48f130.cpp 145); measured neutral. Later: rename blk14e8 (e.g. stageRef) |
| 0x14fc | 0x4 | stage | CarSub* | CarStageRef blk14e8 (.stage, Stage*) | overlap + type | CarSub is a Stage view (surface[] at 0x33c, aiPath at 0x1368). stage.h's Stage has aiPath 0x1368 but no member at 0x33c; until it does, `((CarSub*)car->blk14e8.stage)->surface` (unk_49b8e0.cpp 1363, measured neutral) and `->aiPath` (unk_490950.cpp 389). Note: unk_481390.h also has its own partial `class Stage` view (line 423) |
| 0x1e44 | 0x10 | wheelSurface[4] | int | int wheelSurface[4] | same | |
| 0x1becc | 0x4 | player | Player* | void* player | type | `Player* player` in the merged class; measured neutral |
| 0x1bef4 | 0x4 | replayEndTime | int | CarRecorder recorder @0x1bed0 | overlap | CarRecorder is RecPool (unk_401000.h: same ctor 0x401270 / dtor 0x4012d0, 0x2c bytes, lastTime at +0x24). Member becomes `RecPool recorder`; uses -> `recorder.lastTime` (unk_481390.cpp 1404, unk_4856e0, unk_491fb0 471); measured neutral incl. the ctor/dtor TU |
| 0x1c907 | 0x1 | finished | BYTE | BYTE unk1c900[8] | pad | split: `BYTE unk1c900[7]; BYTE finished;` |
| 0x1c908 | 0x4 | messageId | int | int messageId | same | |
| 0x1c90c | 0x4 | messageTime | int | int messageTime | same | |
| 0x1f120 | 0x4 | checkpoint | int | int checkpoint | same | |
| 0x1f138 | 0x4 | unk1f138 | int | int ringMonotonic | name | ringMonotonic (unk_481390.cpp 276, unk_491fb0.cpp 572); measured neutral |
| 0x1f13c | 0x4 | speedSq | int | int speedSq | same | (Car has no offset comment here; offsetof confirms 0x1f13c) |
| 0x1f140 | 0x4 | distanceDriven | float | BYTE unk1f140[4] | pad | `float distanceDriven;` replaces the pad |

## 2. Method sets

- Car (unk_481390.h): 93 declarations (ctor 0x45e480 with `void* a, ..., int g`, dtor 0x461a40, 91 methods).
  87 are defined as `Car::` in 17 TUs: unk_452b20 (5: 0x452b20, 0x452eb0, 0x453940, 0x454d10, LoadDriver 0x455070),
  unk_4581f0 (CollectNearbyGeometry 0x4581f0 NM, CollideWithCar 0x458590, ApplyCarCollisions 0x458690),
  unk_458700 (ShiftToSelectedGear 0x4590b0), unk_459230 (Draw459270 0x459270), unk_459890 (15: AddContact
  0x459890 .. GetSteeringDamage 0x45ac90, ProcessContacts 0x459910 NM), unk_45ad10 (10: UpdateSteering 0x45ad40,
  BeginFrame 0x45b2c0, EndFrame 0x45b390, Update 0x45b900, PhysicsStep 0x45bc20, ApplySuspensionForces 0x45c400,
  UpdateWheelContact 0x45c700 NM, SetupBrakes 0x45cb80, PlaceAt 0x45cc30 NM, SetBrake 0x45da60), unk_45dac0
  (SunFactor), unk_45de90 (UpdateLights), unk_45e480 (9: LoadCarIni 0x462350, LoadTiresIni 0x4634e0, LoadTextures
  0x463940 NM, SetLightIntensity 0x4644b0, AttachStage 0x464530, ResetControls 0x464680, AttachLights 0x4646c0,
  ResetState 0x464800, SetObjectField 0x464940), unk_464ab0 (SetupMirrorCamera, DrawMirror), unk_4654f0 (7:
  SetReplayMode .. SetState2), unk_465e90 (5: LoadTyreDynamics, Set{Gearing,Suspension,Balance,Steering}Preset),
  unk_4666a0 (6 sound methods), unk_468720 (6), unk_468c40 (5), unk_469630 (10), unk_46bb90 (Save/RestoreSnapshot).
  Declared, not defined as Car::: FUN_0048e660 (empty folded body, lives elsewhere), and the ctor/dtor (defined as
  CarObject::).
- CarObject (unk_45e480.h): 29 declarations; defined as `CarObject::`: ctor 0x45e480 (NM), dtor 0x461a40,
  ResetMessage 0x464a50 (unk_45e480.cpp), LoadWipers 0x455ec0, LoadRainDrops 0x4560a0 (unk_452b20.cpp).
  16 names declared on both (the ctor calls them): AttachLights, AttachStage, FUN_0048e660, InitSounds, LoadCarIni,
  LoadTextures, LoadTiresIni, LoadTyreDynamics, ReleaseSounds, RepairAll, ResetControls, SetBalancePreset,
  SetGearingPreset, SetLightIntensity, SetSteeringPreset, SetSuspensionPreset.
  Four CarObject declarations are the same functions under other names (phantoms today): Reset = Car::ResetState
  0x464800, SetVectorValue = Car::SetObjectField 0x464940, FUN_00455070 = Car::LoadDriver 0x455070, SetCockpit =
  Car::SetCockpitView 0x4691e0. In the merge they are dropped and the three ctor call sites renamed
  (unk_45e480.cpp 849 LoadDriver, 855 SetCockpitView(0), 1282 ResetState()); SetVectorValue has no call site.
- Ctor signature: keep CarObject's `(CarTextureCache* a, int b, int c, int d, int e, int f, unsigned int g)`. The
  only `new Car` (unk_490950.cpp 260) passes GameView::textures1/textures2 (BYTE arrays today): needs GameView to type
  them as CarTextureCache (iteration-205 lead) or a cast.
- File-local views reached through `this` casts in the method TUs (to delete after the switch): unk_452b20
  F2_CarView F_CarView G_Car H_Car J_CarView J_RainView LDRaw LoadDriverView; unk_4581f0 M2_Car; unk_458700 IC_Car;
  unk_459230 EnvCar; unk_459890 CarDamageView ContactView; unk_45ad10 W4_CarView W6_Car W7_Car (+ 5 CarObject casts);
  unk_45dac0 SunCar; unk_45de90 LightsCar; unk_45e480 CarIniView CarLightsView CarSetupView CarTextureView DriveCar
  StageCarView; unk_464ab0 MirrorCar; unk_4654f0 CarReplayView CarStateView; unk_465e90 CarSetupView; unk_4666a0
  CarSoundView; unk_468720 RaceCar; unk_468c40 CarModelView; unk_469630 CarGaugeView CarMixView CarRenderView EmitCar;
  unk_46bb90 CarSnapView.

## 3. Blockers, measured

Who needs the full class: a syntax sweep with Car's data members replaced by one BYTE blob and its methods renamed
lists 33 TUs: the 17 method TUs plus unk_401270, 41b9e0, 4303e0, 445e80, 44d260, 4563e0, 46c2c0, 4807d0, 481390,
4856e0, 48f130, 48f670, 490950, 491fb0, 49b8e0, 49fee0. Five of them already include unk_45e480.h (452b20, 45e480,
45ad10, 4303e0, 445e80); 28 do not. All other TUs only need `class Car;`.

a) Heavy include alone (unk_45e480.h added before the first project include, Car unchanged). 16 of 28 compile:
   unk_401270, 41b9e0, 44d260, 4563e0, 4581f0, 45dac0, 45de90, 465e90, 468720, 468c40, 46bb90, 481390, 48f130, 48f670,
   49b8e0, 49fee0: all MATCH unchanged (NONMATCHING counts unchanged), except unk_41b9e0.cpp whose static-initializer
   symbols renumber: `// SYMBOL: _$E15` -> `_$E20`, `_$E17` -> `_$E21` (then 18/18 + 4 NM). New warning C4099 from
   include/unk_46a8a0.h:23 (`struct CarBody` vs `class CarBody`). LoadSlot 0x44d6a0 stayed exact.
   12 collide:
   - FloatToInt redefinition (unk_479170.h and model_triangle_cache.h define it; 18 TUs define identical local copies):
     unk_459890, 464ab0, 4654f0, 4666a0, 4807d0, 491fb0, 4856e0, 490950 (and others once they include it).
   - RawVec3 defined in both unk_469630.h and unk_4666a0.h: unk_469630.
   - T_56b0b4: unk_458700.cpp needs unk_495640.h before rallytrophy.h (include order only).
   - ModelObject: model_triangle_cache.h (`: SceneNode`, full method set) vs unk_45e480.h (`: EffectBase`, 0x12c):
     unk_4856e0, 490950, 491fb0.
   - NameString / TyreSurface: unk_45e480.h includes unk_46c2c0.h under `#define NameString NameString_46c2c0` /
     `TyreSurface_46c2c0`; the Wheel TU unk_46c2c0.cpp then sees the renamed types (C2440 / C2065).
   - CrossProduct 0x4203e0 declared twice (unk_46c2c0.h by value, unk_459230.h as `Vec3*(Vec3*, EnvVec&, EnvVec&)`):
     unk_459230.cpp 199 `(m.SetIdentity(), CrossProduct)(...)` cannot resolve the overload.
b) Type alignment of old Car to CarObject (in unk_481390.h, Car still separate): steerAnalog int->float,
   steerRange/2 -> lockLeft/Right, unk1f138 -> ringMonotonic, viewOffset..unk100c -> float interiorLoc/bumperLoc/
   hoodLoc with `extern float` DATs: unk_490950, 491fb0, 49b8e0, 481390 = MATCH 121 / NM 5 / DIFF 0, unchanged.
c) The switch (merged class, 19 TUs: the 10 method/user TUs that compile, the 5 existing includers, the 4 reactor TUs):
   MATCH 263 / NM 14 / DIFF 1; the one DIFF was the dtor's `// SYMBOL: ??1CarObject@@QAE@XZ` (-> `??1Car@@QAE@XZ`;
   likewise `??0CarObject@@...` -> `??0Car@@QAE@PAVCarTextureCache@@HHHHHI@Z`). UpdateWheelContact 1138/235 and
   PlaceAt 3614/824 unchanged; ctor 13661/8622 unchanged.
d) Full runs. Run 1 (switch only, no user-TU fixes): MATCH 1608 / NM 52 / DIFF 416 / COMPILE FAILED 17; the 416 DIFF
   are exactly the marked functions of the 17 failed TUs: every compiled TU exact, i.e. removing Car's body from
   unk_481390.h (seen by ~120 TUs) flipped nothing. Run 2 (switch + body CarBody*, Player* player, RecPool recorder,
   finished/distanceDriven split out, FloatToInt and RawVec3 headers, includes in 28 TUs, the renames of section 1):
   MATCH 1818 / NM 56 / DIFF 206 / COMPILE FAILED 6 (unk_459230, 46c2c0, 4856e0, 490950, 491fb0: collisions above;
   unk_45e480: GlowObject parent type, fixed afterwards and re-run single-file: 22/22 + 2 NM unchanged). 206 = their
   marked functions; everything compiled was exact.
e) Reactors (residue arithmetic). LoadConfig 0x411600 (unk_411170), SnowFall 0x474c50 (unk_474c50), LoadSlot
   0x44d6a0 (unk_44d260) and FUN_004a2440 (winmain) all stayed exact in both full runs. The iteration-199 weights would
   have predicted a flip: the old Car body is 51 data members + 93 prototypes (38 with 0 params, 41 with 1, 9 with 2,
   3 with 3, 1 with 4, 1 with 7), about -223 symbols (= 33 mod 64) for unk_411170/474c50, residue 33 is not in
   LoadConfig's exact set {0,3,4,5,23,24,26,29,30,34,36,37,38,41,43,45,54}. So class-scope declarations in a class
   that is never used in the TU apparently do not feed the mod-64 table the way file-scope ones and used-class members
   do, or the count is not a plain sum. Do not plan on predicted residues: each step below is checked with a full
   run, and a flip is settled with the iteration-199/205 recipe (unused-typedef probe k = 0..16 in a scratch copy to
   find the needed offset, then real evidenced members/declarations of that weight, tagged `fakematch:`). Highest
   exposure: winmain.cpp (FUN_004a2440), because it includes unk_45e480.h and every header step changes its count;
   iteration 205 shows it flips on CarObject member changes.
f) EH states (Vec3 / ScenePoint members vs plain floats). Not a switch issue: member *types* in the merged class are
   CarObject's (they must stay: the ctor's 78 EH states 0..0x4d need ctrl0..11, hitNormal/hitPoint/hitDepth,
   vec2030.., windowPos.. as Vec3 with ctor/dtor). The cost appears only when a method's file-local view is replaced
   by the real members and the code then builds Vec3 temporaries: iteration 205 measured W7_Car -> Car in PlaceAt
   0x45cc30 as 3614/824 -> 3640-3661 / 2593-3121 (Vec3 `.x = .y = .z = 0` store groups scheduled differently from
   float[3]); W4_CarView (BeginFrame/EndFrame/Update) uses ctor-free W4_Vec3 operators on accel/prevVel/vel
   (0x1384/0x1390/0x139c = ctrl0..2); W6_Car/W7_Car wheel pos/normal are plain float[3] or ScenePoint (iteration-145
   lever) where Wheel has Vec3. Member access itself adds no EH state; only Vec3 temporaries/locals do.

## 4. Steps (each separately verifiable; acceptance for every step: full run MATCH 2024 / NONMATCHING 61 / DIFF 0 /
## COMPILE FAILED 0, reloccheck 0 definite, relocset 7, exact NONMATCHING numbers unchanged, no `//` line lost)

1. **Old Car vocabulary, count-neutral part** (unk_481390.h + users): steerRange/steerRange2 -> lockLeft/lockRight,
   unk1f138 -> ringMonotonic, steerAnalog int -> float (unk_49b8e0 642, unk_490950 716), viewOffset/unkff8/unkffc/
   unk1000/unk1004/unk1008 int -> float (keep six members for now so the member count stays), DAT_00508d94..dbc ->
   `extern float` (unk_491fb0). Risk: low (measured neutral in the four user TUs; renames and retypes do not change
   the count; reactors to confirm in the full run).
2. **CarObject types and members** (unk_45e480.h, unk_45e480.cpp): `CarBody* body` (ctor `body = (CarBody*)bo`,
   GlowObject parent CarBody*), `Player* player`, CarRecorder -> RecPool (include unk_401000.h, delete CarRecorder),
   split `finished` 0x1c907 and `distanceDriven` 0x1f140 out of padding, drop the four phantom duplicates (Reset,
   SetVectorValue, FUN_00455070, SetCockpit; rename the three ctor calls). Risk: medium, only for winmain.cpp's
   FUN_004a2440 (count change in a TU that includes unk_45e480.h); codegen of the ctor/dtor measured unchanged.
3. **Header hygiene so unk_45e480.h can be included anywhere** (one sub-step each, each a full run):
   3a. include/float_to_int.h (guarded) holds FloatToInt; unk_479170.h and model_triangle_cache.h include it; the 18
       identical local copies are replaced by the include at the same place. Risk: low (measured neutral in run 2).
   3b. include/raw_vec3.h holds RawVec3; unk_469630.h and unk_4666a0.h include it. Risk: low (measured).
   3c. unk_458700.cpp: unk_45e480.h after unk_495640.h. Risk: low (measured).
   3d. Wheel header names: give unk_46c2c0.h's NameString/TyreSurface their own names (or unify them with the
       unk_4666a0.h ones if the layouts and inline splits agree) and remove the `#define` pair from unk_45e480.h.
       Risk: low (names), not measured.
   3e. CrossProduct 0x4203e0: one declaration, or rename the unk_459230.h EnvVec view; keep Draw459270's call shape.
       Risk: low-medium (Draw459270 0x459270 depends on the comma-expression call); reloccheck must still resolve the
       call target.
   3f. ModelObject: either forward-declare it in unk_45e480.h (Car holds only ModelObject* pointers) and move the
       EffectBase-based definition to a header that only unk_45e480.cpp / unk_452b20.cpp include, or unify it with
       model_triangle_cache.h's class (needs the SceneNode vs EffectBase question settled). Risk: medium (winmain count;
       the unification route touches the model TUs 4a65c0/4a7d30/4a7f30/4a7fd0/4a8560/4a8ae0/4aa430).
4. **Include unk_45e480.h in the 28 Car-user TUs** (still two classes; can go in two batches: the 16 measured clean
   first, the 12 after step 3). Also `class CarBody;` in unk_46a8a0.h:23 (C4099) and unk_41b9e0.cpp SYMBOLs
   `_$E15 -> _$E20`, `_$E17 -> _$E21`. Risk: low (16 measured exact incl. LoadSlot's TU).
5. **The switch**: unk_481390.h `class Car {...}` -> `class Car;` (keep CarSetup/CarSub/CarWheel until step 6);
   unk_45e480.h `class CarObject` -> `class Car` (ctor/dtor, CAROBJECT_OFFSET checks; rewrite the "Why a second class"
   header comment), the 75 Car method declarations it lacks merged in, Car's own ctor/dtor declarations replaced by
   CarObject's; `CarObject` -> `Car` in unk_45e480.cpp, unk_45ad10.cpp, unk_452b20.cpp and the two SYMBOL lines; old
   member uses renamed per section 1 (contact -> blk14e8.applied, stage -> blk14e8.stage, wheels -> wheel, clutch ->
   drivetrain.clutch, replayEndTime -> recorder.lastTime, unk0..unk10 -> setup[], viewOffset.. -> interiorLoc/
   bumperLoc, unk100c -> &hoodLoc); `new Car` gets a CarTextureCache* argument. Risk: low for codegen (measured: all
   compiled TUs and all reactors exact); the work is the rename list, verified by compile errors.
6. **Clean-ups after the switch**: CarWheel (only unk_49b8e0) and CarSub (Stage member at 0x33c needed in stage.h)
   go; `int setup[5]` vs CarSetup settled; blk14e8 renamed; the per-file Game/Stage duplicates are separate leads.
   Risk: low.
7. **Views to members, one TU per step** (quality work, each with per-file counts): easy first (views that only read
   scalars: SunCar, LightsCar, MirrorCar, IC_Car, M2_Car, EnvCar, CarSetupView, RaceCar, CarModelView, CarSnapView,
   CarGaugeView/CarMixView/CarRenderView/EmitCar, CarSoundView, CarReplayView/CarStateView, CarDamageView/
   ContactView, the unk_452b20 and unk_45e480 views). Risk: low-medium each (int-vs-float members and EH temporaries;
   a view whose member type differs from Car's is a type question to settle, not a cast).
   Last and hardest: W4_CarView (0x45b2c0/0x45b390/0x45b900), W6_Car (UpdateWheelContact 0x45c700, NM) and W7_Car
   (PlaceAt 0x45cc30, NM): need ctor-free vector helpers (`__forceinline` free functions on float*/Vec3&, the
   inline-helper lever) so the code does not build Vec3 temporaries; risk high, keep the two NONMATCHING functions'
   numbers as the guard and leave their views (documented) if no helper shape reproduces them.

Biggest blocker: header collisions of the full Car header in Car-user TUs (step 3), above all the two ModelObject
classes (model_triangle_cache.h vs unk_45e480.h), which keep unk_4856e0, 490950 and 491fb0 from seeing the one Car.
The switch itself and the type alignments measured neutral; the reactor risk is concentrated in winmain.cpp.
