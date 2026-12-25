# Keys of the configuration files

Grammar and checksum: [config-files.md](config-files.md). In all tables:

- Every key must be in the file: there are no defaults in the program. The default is what the shipped file says.
- `[1-6]` is one of these digits, `<00-31>` a counted number with leading zeros, `<1-10>` one without, `(A/B)` one of these words.
  `<S>` is one of the 20 surfaces R0..R4, T0..T9, S0..S4 (numbers 0..19 in this order), `<S15>` one of the first 15.
- `python3 -I tools/formats/keys_doc.py` compares every key and type below with the source. "Field" is the name in our source.
- The parser checks no range. A number that the game uses as an index is then read past the end of the table.
- Units come from the arithmetic of the source; where the source shows none, from the comments in the shipped files.
- `PROD5`: three numbers {a, b, c} become the five setup steps {a b, (a + 1) b / 2, b, (c + 1) b / 2, c b}. The middle number has the unit.
- `MID5`: {a, b, c} become {a, (a + b) / 2, b, (b + c) / 2, c}.
- Gear ratios {a, r, c} become a r, (a + 1) r / 2, r, (c + 1) r / 2, c r for gearing setup 0..4 (0x46a8a0 file, `SetGearing`).

## Values that the game derives

- Static spring length per setup: `frontStatic = frontRest - Mass * 2.4525 / frontConst` (a quarter of the weight, g = 9.81), and the inverse
  of it and of the travel up to the maximum length. The same for the rear.
- Effective tyre values: the block `Dyn<NN>` of the tyre set's dynamics file times the block `Tire<set>` of the car.
- Wheel relaxation: 1 / (pi * TireRadius) sideways and ten times that lengthwise.
- Opponent times (0x490950 file, `SimulateStageTimes`), per split: base + spread * (1 - Rate / 100) + random(0..1) * spread * Errors / 100, and with
  a chance of Fatals percent up to 4.095 s more; rounded down to 10 ms and summed.

## Quirks of the original

- `WheelAligningTorqueLimits` has no effect: `Car::aligningTorque` (+0x1e00) is compared with it in `UpdateVisuals`, but nothing in the program
  writes that member.
- `<S>Damage` (20 keys), `EngineSoundIdle`, `ExhaustSoundIdle`, `DriverName` and `DriverNationality` must exist and are never read.
- `WheelDisplacement` is copied into a function-local static the first time a car is drawn (src/car_animation.cpp, `shakeGain`): the value of the
  first car then holds for all cars until the program ends.
- The length of Russia stage 6 is set to 4.8 in the program, whatever info.ini says.
- The time of day in the stage menu takes `time & 1` as its last digit, where `time % 10` was meant. 1415 shows as 14.11.
- The stage files 9 and 10 of rallies 2 to 5 (`stagetimes9.ini`, `stagetimes10.ini`) are leftovers with other keys. Those rallies have 8 stages.

## data/cars/car_<1-22>/car.ini

Reader: Car::LoadCarIni 0x462350, checksum required. Keys: `CarIniKeys` (100). Fields are members of Car (include/car.h).

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `Mass` | float | bodyMass | kg |
| `MomentOfInertia` | 3 floats | momentOfInertia | m², per kg: multiplied by Mass at load |
| `CenterOfMass` | 3 floats | centerOfMass | m, in the model's space |
| `AeroDrag` | 3 floats | aero | drag factor per body axis (x, y, z); force = factor * speed², grows by 40 % with full body damage |
| `AeroDragLoc` | 3 floats | aeroDragLoc | m, point where the drag acts (src/car_physics.cpp) |
| `DownForceConst` | float | downForceConst | force = const * speed² * ground factor |
| `CenterOfDownForce` | 3 floats | downForceCenter | m, point where the downforce acts |
| `Damping` | 2 floats | linearDamping, angularDamping | damping factors of the body |
| `DamageSpeedRange` | 2 floats | damageSpeedMin, damageSpeedMax | m/s of the hit: no damage below the first, full damage at the second |
| `WheelDisplacement` | float | steeringShake.x | how far the steering wheel shakes, in steering units (-1..1) |
| `WheelAligningTorqueLimits` | 2 floats | steeringShake.y, .z | aligning torque where the shaking begins, and where it is full; no effect (see quirks) |
| `FrontTraction`, `RearTraction` | int | frontTraction, rearTraction | 0 or 1: the axle is driven |
| `BrakeBalance` | 3 floats | brakeBalance | front share of the brake torque for setup 0, 2, 4; setups 1 and 3 take the mean (0x466590) |
| `BrakeTorque`, `HandBrakeTorque` | float | brakeTorque, handBrakeTorque | N m |
| `SteeringSpeeds` | 2 floats | steeringSpeeds[0..1] | speed of the digital steering near the centre, and at full lock |
| `SteeringLimit` | float | steeringLimit, steeringReduction | read and stored, but nothing uses them: no effect |
| `SteeringReduction` | float | as above | as above |
| `TireTurnAngleIn` | float | tireTurnAngleIn, tireTurnAngleOut | degrees, stored in radians; times 0.75 .. 1.25 for steering setup 0..4 (0x466610) |
| `TireTurnAngleOut` | float | as above | as above |
| `TireCenteringSpeed` | float | tireCenteringSpeed | share of the steering that is lost per second without input (0.8 = 80 %) |
| `TireWidth`, `TireRadius` | float | tireWidth, tireRadius | m; the radius also gives latRelaxRate = 1 / (pi * r) and lonRelaxRate = 10 times that |
| `TireMass` | float | tireMass, invTireMass | kg |
| `FrontTireMomentOfInertia`, `RearTireMomentOfInertia` | float | same names | kg m² of one wheel |
| `SolidRearAxle` | int | solidRearAxle | 0 or 1 |
| `FrontSuspensionMinLength`, `FrontSuspensionMaxLength`, `RearSuspensionMinLength` | float | frontSuspMin, frontSuspMax, rearSuspMin, rearSuspMax | m |
| `RearSuspensionMaxLength` | float | as above | as above |
| `FrontSuspensionRestLength` | 3 floats | frontRest[5], rearRest[5] | m: soft, default, hard = setups 0, 2, 4; setups 1 and 3 are the means (MID5) |
| `RearSuspensionRestLength` | 3 floats | as above | as above |
| `FrontSuspensionConst`, `RearSuspensionConst` | 3 floats | frontConst[5], rearConst[5] | {factor soft, N/m, factor hard} (PROD5, see below) |
| `FrontRollBarStiffness`, `RearRollBarStiffness` | 3 floats | frontRollBar[5], rearRollBar[5] | {factor, stiffness, factor} (PROD5) |
| `FrontBumpDamp`, `RearBumpDamp` | 3 floats | frontBump[5], rearBump[5], frontRebound[5], rearRebound[5] | {factor, N s/m, factor} (PROD5) |
| `FrontReboundDamp`, `RearReboundDamp` | 3 floats | as above | as above |
| `FrontBumperLength`, `RearBumperLength` | float | frontBumperLength, rearBumperLength | m, length of the rubber stop |
| `FrontBumperConst`, `RearBumperConst` | float | frontBumperConst, rearBumperConst | N/m of the rubber stop |
| `FrontCamberAngle`, `RearCamberAngle`, `FrontCamberTravelUp`, `FrontCamberTravelDown` | float | same names | degrees, stored in radians |
| `RearCamberTravelUp`, `RearCamberTravelDown` | float | as above | as above |
| `HoodAngle`, `TrunkAngle` | float | hoodNormal, hoodDirection, trunkNormal, trunkDirection | degrees, direction of the hinge axes |
| `HoodMaxAngle`, `TrunkMaxAngle` | float | hoodMaxAngle, trunkMaxAngle | degrees, stored in radians |
| `NumWipers` | int | numWipers | 0..2 |
| `WiperAnimSpeed` | float | wiperAnimSpeed | wiper cycles per second |
| `WiperRadius` | 2 floats | wiperRadius[2] | m, inner and outer end of the blade |
| `Wiper1Angle`, `Wiper2Angle` | 2 floats | wiper1Angle, wiper2Angle | degrees (from, to), stored in radians |
| `Wiper1Pivot`, `Wiper2Pivot` | 3 floats | same names | m |
| `Reflection` | float | reflectivity | 0..1; times 256, at most 255, is the alpha of reflecting materials |
| `OpacityBias` | float | opacityBias | alpha of the windows; times 256 is Texture::alphaBoost |
| `DriveLightLocation` | 3 floats | driveLightPos | m |
| `DriveLightColor` | 3 floats | driveLightColor | RGB 0..1; has no effect: the constructor 0x45e480 replaces it by (1, 1, 0.85) |
| `DriveLightAngle` | float | driveLightAngle | degrees |
| `FrontFlareRadius`, `RearFlareRadius`, `BrakeFlareRadius`, `ReverseFlareRadius` | float | flare[0..3].radius | m, size of the light flare |
| `FrontFlareSharpness`, `RearFlareSharpness`, `BrakeFlareSharpness` | float | flare[0..3].exponent | exponent of the falloff with the view angle |
| `ReverseFlareSharpness` | float | as above | as above |
| `FrontFlareAlphaMin`, `RearFlareAlphaMin`, `BrakeFlareAlphaMin`, `ReverseFlareAlphaMin` | float | flare[0..3].bias | smallest alpha |
| `InteriorLoc`, `BumperLoc`, `HoodLoc` | 3 floats | interiorLoc, bumperLoc, hoodLoc | m, camera positions; InteriorLoc goes to CameraTable::presets[8], BumperLoc to [7], HoodLoc to [6] |
| `DriverLoc`, `CoDriverLoc` | 3 floats | driverLoc, coDriverLoc | m, seats |
| `DriverType` | int | driverType | digit of data/drivers/driver<N>/ (one digit only) |
| `FFFrictionNominalLoad`, `FFCenteringNominalLoad` | float | ffFrictionNominalLoad, ffCenteringNominalLoad | N, load that gives force feedback factor 1 |
| `FFFrictionOffset`, `FFCenteringOffset` | float | ffFrictionOffset, ffCenteringOffset | offset of the force feedback factor |
| `OverlayMeterLocation` | 2 floats | dashPos | pixels on the 1024 x 768 screen, top left of the dial |
| `OverlaySpeedLocation`, `OverlayRpmLocation`, `OverlayGearLocation` | 2 floats | same names | pixels inside the 256 x 256 dial |
| `OverlaySpeedSize`, `OverlayRpmSize` | 3 floats | overlaySpeedSize, overlayRpmSize | needle: width, length, pivot offset |
| `OverlayRpmMax`, `InteriorRpmMax` | float | same names | rpm at the end of the scale |
| `OverlaySpeedMax`, `InteriorSpeedMax` | float | same names | speed at the end of the scale |

## data/cars/car_<1-22>/engine.ini

Reader: Drivetrain::LoadConfig 0x46a920, checksum required. Keys: `DrivetrainKeys` (58). Fields are members of Drivetrain.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `InertiaEngine`, `InertiaDriveShaft` | float | inertiaEngine, inertiaDriveShaft | kg m² |
| `EngineFriction` | float | engineFriction | friction of the engine |
| `DifferentialBias`, `DifferentialLock` | float | same names | added to the speed of both wheels before they are compared; lock 0..1 |
| `ClutchReleaseTime`, `GearShiftTime`, `ClutchEngageTime` | float | same names | s |
| `NumGears` | int | numGears | forward gears, at most 6 |
| `GearRRatio` | 3 floats | rawRatio[0] | {factor short, ratio, factor long} for the gearing setups; reverse |
| `Gear[1-6]Ratio` | 3 floats | rawRatio[2..7] | the same; rawRatio[1] (neutral) is a copy of gear 1 |
| `GearRInertia`, `Gear[1-6]Inertia` | float | gearInertia[0], [2..7] | kg m²; gearInertia[1] is a copy of gear 1 |
| `Gear[1-5]ShiftUp` | float | shiftUp[2..6] | rpm of the automatic gearbox; shiftUp[7] = 9999999 |
| `Gear[2-6]ShiftDown` | float | shiftDown[3..7] | rpm; shiftDown[2] = 1 |
| `EndRatio` | float | endRatio | final drive |
| `IdleRpm`, `ExhaustPeakRpm` | float | same names | rpm |
| `TorqueMax` | float | torqueMax | N m, multiplied by TorqueMultiplier of game.ini |
| `TorqueCurveParams` | int | curvePoints | number of used curve points, at most 20 |
| `Torque<00-19>` | 2 floats | curve[20] | {rpm, factor of TorqueMax}; all 20 must be there |

## data/cars/car_<1-22>/tires.ini

Reader: Car::LoadTiresIni in src/car.cpp, checksum required. Keys: `TireKeys` (45). One block per tyre set 0..4. The values are factors:
LoadTyreDynamics multiplies the surface table with them. Fields of TyreSurface.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `Tire[0-4]RollingResistance` | float | rollingResistance | factor |
| `Tire[0-4]InducedDragCoeff` | float | inducedDrag | factor |
| `Tire[0-4]PneumaticTrail`, `Tire[0-4]PneumaticOffset` | float | pneumaticTrail, pneumaticOffset | factor |
| `Tire[0-4]ZStiffness`, `Tire[0-4]XStiffness` | 3 floats | zStiffness, xStiffness | factors, z = along the car, x = sideways |
| `Tire[0-4]CStiffness` | 2 floats | cStiffness | factors, camber |
| `Tire[0-4]ZFriction`, `Tire[0-4]XFriction` | 2 floats | zFriction, xFriction | factors |

## data/global/dynamics/tire<0-4>dynamics.ini

Reader: Car::LoadTyreDynamics 0x465e90, checksum required. Keys: `TyreKeys` (270). One block per surface kind 00..29: the value of `<S>Dynamics` in
stage<N>.txt. Goes to Car::tyreSurface[30], times the car's tires.ini block.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `Dyn<00-29>RollingResistance` | float | rollingResistance | coefficient |
| `Dyn<00-29>InducedDragCoeff` | float | inducedDrag | coefficient |
| `Dyn<00-29>PneumaticTrail`, `Dyn<00-29>PneumaticOffset` | float | pneumaticTrail, pneumaticOffset | m |
| `Dyn<00-29>ZStiffness`, `Dyn<00-29>XStiffness` | 3 floats | zStiffness, xStiffness | stiffness curve with the load |
| `Dyn<00-29>CStiffness` | 2 floats | cStiffness | camber stiffness |
| `Dyn<00-29>ZFriction`, `Dyn<00-29>XFriction` | 2 floats | zFriction, xFriction | friction curve with the load |

## data/cars/car_<1-22>/Sounds.ini

Reader: Car::InitSounds 0x4666a0. Keys: `SoundKeys` (25). Files are WAV names in the car's folder. Index [0] of the layers is not filled: the two Idle
keys must exist but nobody reads them.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `EngineThrottleRpm` | float | throttleRpm | rpm |
| `EngineSoundIdle`, `ExhaustSoundIdle` | string | not read | file name |
| `EngineSound[1-3]`, `ExhaustSound[1-3]` | string | engineLayer[1..3].sample, exhaustLayer[1..3].sample | file name |
| `EngineSound[1-3]Range`, `ExhaustSound[1-3]Range` | 3 floats | range | rpm: lower end, middle, upper end of the sample's range (SoundRange) |
| `EngineSoundFadeRange`, `ExhaustSoundFadeRange` | float | fade | rpm of the cross-fade |
| `EngineSoundVolume`, `ExhaustSoundVolume` | float | volume | 0..127 without throttle, times the engine volume setting |
| `EngineSoundVolumeAcc`, `ExhaustSoundVolumeAcc` | float | acc | 0..127 with throttle |
| `EngineLoc`, `ExhaustLoc` | 3 floats | engineLoc, exhaustLoc | m |
| `EngineAttenuation`, `ExhaustAttenuation` | 2 floats | SoundSource::SetRange | m: full volume within, silent beyond |

## data/cars/car_<1-22>/info.ini

Reader: the car menu, src/car_select_menu.cpp near 0x420db0. Keys: `g_carInfoKeys` (11). Display only, turned into text at load. With "miles" on, the
numbers are converted.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `Name`, `FullName` | string | name, fullName | text |
| `Year` | int | text | year |
| `EngineCyl`, `EngineCC`, `Power` | int | text | cylinders, cm³, hp |
| `Transmission` | int | text | 0 picks one text, any other value the second |
| `Length`, `Width`, `Height` | int | text | mm |
| `Weight` | int | text | kg |

## data/extras/ai_<1-22>.ini

Reader: AIDriver::Init in src/ai_driver.cpp. Keys: `g_aiKeys` (8). Added to the defaults g_ai* (0x500cf8..). The per-car file cars/car_<N>/ai.ini has
the same keys but version 1.01 never opens it.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `DriverName`, `DriverNationality` | string, int | not read | must exist |
| `BrakingEnd`, `BrakingHardness`, `BrakingStart` | float | tuning[0], [1], [2] | added to the default |
| `OversteeringStrength`, `SlowDownHardness`, `SlowDownStart` | float | tuning[3], [4], [5] | added to the default |

## data/settings/cpu<01-19>.ini

Reader: Player::Player(kind, index) in src/player.cpp. Keys: `g_cpuKeys` (58). One computer opponent. Used by Player::SimulateStageTimes to invent
his times.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `Name` | string | name | text, copied unchecked into the player's name (0x20 bytes) |
| `Nationality` | int | nationality | flag index |
| `CarModelNovice`, `CarModelIntermediate`, `CarModelExpert` | int | carModel | 1..22, by difficulty |
| `CarModelFTCNovice`, `CarModelFTCIntermediate`, `CarModelFTCExpert` | int | carModel | the same in an FTC race (even car models) |
| `Track[1-5]Errors` | float | aiTable[0..4] | percent of CPUGaps<level> that may be added at random to each split |
| `Track[1-5]Fatals` | float | aiTable[5..9] | percent chance per split of a mistake of up to 4.095 s |
| `Track[1-5]Rate[1-8]` | float | aiTable[10..49] | percent skill per stage: missing skill is added as a share of CPUGaps<level> |

## data/tracks/track<1-5>/data/stage<N>.txt

Reader: Stage::LoadConfig 0x411600. Keys: `g_stageIniKeys` (285). Fields of Stage and Stage::scene. Colours are 0..255 in the file and times
0.003921569 (1/255) in memory, unless noted. The number of <S> is the `surfaceId` of the BMF materials.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `AnimalSpeed` | 2 floats | scene.animalSpeed[2] | m/s: walking, running from the car |
| `AnimalAnimationSpeed` | float | scene.animalAnimationSpeed | animation phase per metre |
| `AnimalPropability` | float | scene.animalPropability | 0..1, chance per passing (the key is spelt like this) |
| `AnimalActivateDistance`, `AnimalScareDistance` | float | same names in scene | m |
| `LensFlare` | int | scene.lensFlare | 0 or 1: load the sun from LensFlareSettings |
| `LensFlareSettings` | string | scene.lensFlareSettings | file name in data/global/flares/ |
| `FlareAlphaScale` | float | scene.flareAlphaScale | brightness of the cars' light flares |
| `WeatherEffect` | int | scene.weatherEffect | 0 none, 1 rain, 2 snow |
| `FogMode` | int | scene.fogMode | render device fog mode, 0 = off |
| `FogColor` | 3 floats | scene.fogColor | 0..255, stored as bytes |
| `FogRange`, `FogDensity` | 2 floats, float | scene.fog.x, .y, .z | m: start and end; density |
| `DriveLightIntensity` | float | scene.driveLightIntensity | strength of the headlights |
| `AmbientColor` | 3 floats | scene.ambientColor | colour; also base of the car colour tables (0x4701b0) |
| `SunColorStatic` | 3 floats | scene.meshTint | colour multiplied into the vertex colours of the track at load |
| `SunColorDynamic` | 3 floats | scene.lightColor | colour of the sun light on cars |
| `ShadowRange`, `ShadowScale` | 2 floats | same names in scene | range of the stored shadow value (0..1) and the range it is stretched to |
| `ParticleColor` | 4 floats | scene.particleColor | RGBA of the dust |
| `SkidMarkColor` | 3 floats | scene.skidMarkColor | colour |
| `InteriorWindowColor` | 4 floats | scene.interiorWindowColor | RGBA of the car windows seen from inside |
| `SplashRate[1-4]` | float | splashRate[0..3] | amount of dirt that a wheel throws, per second at full speed |
| `SplashColor[1-4]` | 4 floats | splashColor[0..3] | RGBA 0..255, stored as they are (not divided by 255) |
| `<S>Dynamics` | int | scene.dynamics[id] | 0..29: block Dyn<NN> of the tyre dynamics |
| `<S>Elasticity` | float | scene.elasticity[id] | bounce of the car body |
| `<S>BodyFriction` | float | bodyFriction[id] | friction of the car body |
| `<S>Roughness` | float | roughness[id] | factor of the force feedback friction (0x46c2c0 file, ffFriction) |
| `<S>Sparks` | int | sparks[id] | 0 or 1: sparks when the body scrapes |
| `<S>Splash` | int | splash[id] | 0 none, 1..4 selects SplashRate and SplashColor |
| `<S>Skidmark` | int | skidmark[id] | 0 none, else kind of tyre mark |
| `<S>Effect1`, `<S>Effect2` | int | effect1[id], effect2[id] | kinds of particles at the wheels |
| `<S>Damage` | float | not read | must exist, no function asks for it |
| `<S>Reset` | int | reset[id] | 0 legal, 1 reset after ResetTimeIllegal1, 2 after ResetTimeIllegal2 (0x468720) |
| `<S>ForceRange` | 2 floats | forceRange[id] | two numbers for Wheel::params (force feedback) |
| `<S15>Sound` | string | surfaceSounds[id] | file name in data/global/surfacesounds/, shorter than 2 letters = none; only the first 15 surfaces |

## data/tracks/track<1-5>/data/stagetimes<N>.ini

Reader: Stage::LoadConfig 0x411600. Keys: `g_stageTimesKeys` (26). The level is the difficulty; time trials and network races always take
Intermediate. FTC keys are used in FTC races.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `CommentTimesNovice`, `CommentTimesIntermediate`, `CommentTimesExpert` | 3 floats | commentTimes | s: fast, fair, bad; choose the co-driver's last comment |
| `CommentTimesFTCNovice`, `CommentTimesFTCIntermediate`, `CommentTimesFTCExpert` | 3 floats | as above | as above |
| `CPUSplit[0-9]` | 3 floats | aiBaseTimes[10], aiTimeSpread[10] | s for {novice, intermediate, expert}, stored in ms; spread = time * CPUGaps<level> |
| `CPUFTCSplit[0-9]` | 3 floats | as above | as above |

## data/tracks/track<1-5>/data/stage<N>.snd

Reader: Stage::LoadSounds 0x415370. Keys: `AmbientKeys` (27). Optional: track 2 has no such files. Files are WAV names in data/soundfx/.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `AmbientSound` | string | ambientTrack | file name, played in a loop |
| `AmbientVolume` | int | ambientTrack volume | 0..127, times the effects volume setting |
| `NumberOfEvents` | int | ambientCount | 0..8 |
| `Event[1-8]File` | string | ambient[i] | file name |
| `Event[1-8]Volume` | 2 floats | minVol, maxVol | 0..127, a random value between them |
| `Event[1-8]Delay` | 2 floats | minTime, maxTime | s between two plays; the first wait is random * max |

## data/global/surfacesounds/<name>.ini

Reader: Stage::LoadSounds 0x415370. Keys: `SurfaceKeys` (30). Five sounds per surface. Speeds are km/h in the file and m/s (x 0.2777778) in memory.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `Roll`, `Ground`, `Slide`, `Brake`, `Acc` | string | roll, ground, slide, brake, accelerationSounds | file name in data/soundfx/, may be empty |
| `(Roll/Ground/Slide/Brake/Acc)PitchRange`, `(Roll/Ground/Slide/Brake/Acc)VolumeRange` | 2 floats | - | km/h: the speed range that is mapped to MinMax |
| `(Roll/Ground/Slide/Brake/Acc)PitchMinMax` | 2 floats | - | playback rate factors |
| `(Roll/Ground/Slide/Brake/Acc)VolumeMinMax` | 2 floats | - | volume 0..127 |
| `(Roll/Ground/Slide/Brake/Acc)Attenuation` | 2 floats | - | m: full volume within, silent beyond |

## data/soundfx/3dsounds.ini

Reader: Game set-up in src/game.cpp. Keys: `g_soundsKeys` (128). 32 positional sounds, used by the .spf points (number = index).

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `Sfx<00-31>File` | string | sfx[i].file | WAV name |
| `Sfx<00-31>Height` | float | sfx[i].height | m, added to the y of the point |
| `Sfx<00-31>Volume` | int | sfx[i].volume | 0..127, times the effects volume setting |
| `Sfx<00-31>Attenuation` | 2 floats | sfx[i].attenuation | m: full volume within, silent beyond |

## data/global/flares/<name>.txt

Reader: Stage::InitEnvironment 0x4137c0. Keys: `FlareKeys` (51). The sun: a glow and up to 16 rings along the line through the middle of the screen.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `GlowMap` | string | Sky::SetBase | TGA in data/global/flares/ |
| `GlowSize` | float | Sky::SetBase | size |
| `NumberOfRings` | int | - | 0..16 |
| `Ring<00-15>Map` | string | Sky::AddLayer | TGA name |
| `Ring<00-15>SizeSharpness` | 2 floats | Sky::AddLayer | size, exponent of the falloff |
| `Ring<00-15>ScaleLocRot` | 3 floats | Sky::AddLayer | scale, place on the line, turn |

## data/global/effects/waterfall.ini

Reader: Stage::LoadEffect 0x410720. Keys: `g_waterfallKeys` (4). Materials with `effectKind` 2 (first layer) and 3 (second layer).

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `Fx1UVScale`, `Fx2UVScale` | 2 floats | g_waterfallScale1, g_waterfallScale2 | texture scale |
| `Fx1UVSpeed`, `Fx2UVSpeed` | 2 floats | g_waterfallSpeed1, g_waterfallSpeed2 | texture units per second |

## data/global/effects/river1.ini, river2.ini

Reader: Stage::LoadEffect 0x410720. Keys: `g_riverKeys` (2). Materials with `effectKind` 4 (river 1) and 5 (river 2).

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `Fx1UVScale` | 2 floats | g_waterfallScale1 | texture scale |
| `Fx1UVSpeed` | 2 floats | g_waterfallSpeed1 | texture units per second |

## data/global/effects/lake.ini

Reader: Stage::LoadEffect 0x410720. Keys: `g_lakeKeys` (4). Materials with `effectKind` 6; 32 pictures water_loop.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `FxAnimSpeed` | float | g_waterAnimationRate | pictures per second |
| `FxUVScale` | 2 floats | g_waterScale | texture scale |
| `Fx1UVSpeed`, `Fx2UVSpeed` | 2 floats | g_waterfallSpeed1, g_waterfallSpeed2 | texture units per second |

## data/tracks/track<1-5>/data/info.ini

Reader: src/track_select_menu.cpp (g_trackInfoKeys), src/service_menu.cpp (g_rallyInfoKeys, the same 66 keys). Keys: `g_trackInfoKeys` (66). Fields of
RallyInfo.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `NumberOfStages` | int | numStages | all stages, 8 or 10 |
| `NumberOfNoviceStages`, `NumberOfIntermediateStages` | int | numNovice, numIntermediate, numExpert | stages of the rally at each level |
| `NumberOfExpertStages` | int | as above | as above |
| `NumberOfArcadeStages` | int | numArcade | 2 |
| `FirstArcadeStage` | int | firstArcade | 1-based in the file, minus 1 in memory |
| `Stage<1-10>Length` | float | length[i] | km (display; Russia stage 6 is overwritten with 4.8) |
| `Stage<1-10>Time` | int | timeText[i] | time of day as HHMM; shown wrongly unless it ends in 0 or 1 (see quirks) |
| `Stage<1-10>Surface1Type`, `Stage<1-10>Surface2Type` | int | surfaceText[i] | text number 0xf1 + value |
| `Stage<1-10>Surface1Amount`, `Stage<1-10>Surface2Amount` | int | surfaceText[i] | percent, 0 = not shown |

## data/settings/game.ini

Reader: Game set-up 0x4309d0 and 0x434300. Keys: `g_gameIniKeys` (12). General numbers.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `NumberOfCars`, `NumberOfTracks` | int | screen59e4.count, trackSelect.rallyCount | 22 and 5 |
| `TorqueMultiplier` | float | torqueMultiplier | factor for TorqueMax of all cars |
| `DefaultMusicVolume` | int | defaultMusicVolume | percent |
| `ResetTimeAir`, `ResetTimeJam` | float | g_resetTime* | s: no contact; jammed; standing off the road; surface with Reset 1; with Reset 2 |
| `ResetTimeOutOfTrack`, `ResetTimeIllegal1`, `ResetTimeIllegal2` | float | as above | as above |
| `CPUGapsNovice`, `CPUGapsIntermediate`, `CPUGapsExpert` | float | g_cpuGaps* | share of the split time by which opponents differ |

## data/settings/camera.txt

Reader: LoadCameraPresets 0x457b10. Keys: `G3CameraKeys` (36). CameraTable::presets[9] (0x508ca8). Preset 9 is the cockpit; its position is replaced
by InteriorLoc of the car.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `Camera[1-9]LookAt`, `Camera[1-9]Position` | 3 floats | lookAt, position | m, relative to the car |
| `Camera[1-9]Stiffness` | float | stiffness | 0..1: share of the distance that is left after one second |
| `Camera[1-9]Fov` | float | fov | degrees, stored in radians |

## data/settings/video.ini

Reader: src/race_session.cpp. Keys: `g_videoKeys` (1). One key.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `VideoOutFps` | int | m_fps | frames per second of a recorded picture sequence |

## data/settings/input.ini (patch 1.01 only)

Reader: src/controller_input.cpp. Keys: `g_inputKeys` (14). DirectInput set-up.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `BufferSize` | int | g_inputBufferSize | events |
| `ForceDigitalSteering`, `OverrideRanges` | int | g_forceDigitalSteering, g_overrideRanges | 0 or 1 |
| `AxisMinValue`, `AxisMaxValue` | int | g_axisMinValue, g_axisMaxValue | range asked from DirectInput |
| `Analog(X/Y/Z/RX/RY/RZ)AxisRange` | 2 floats | range | used when OverrideRanges is 1 |
| `SteeringExponent`, `ThrottleExponent`, `BrakeExponent` | float | g_steeringExponent, g_throttleExponent, g_brakeExponent | exponent of the axis curve |

## data/replay/demo.ini (not shipped)

Reader: Game::RunDemo 0x434ba0. Keys: `g_demoKeys` (9). Three demo runs for replay files data/replay/demomode<1-3>.rep, which are not shipped either.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `Demo[1-3]Car`, `Demo[1-3]Track`, `Demo[1-3]Stage` | int | c[], a[], b[] | 1-based numbers |

## data/menu/repairtimes.ini

Reader: src/service_menu.cpp, SMA_Keys. Keys: `SMA_Keys` (12). Work times in the service area.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `TuneTime_(Tyres/Gearbox/Suspension/BrakeBalance/Steering)` | int | tuneTime[0..4] | minutes for a change of the setup |
| `RepairTime_(Body/Gearbox/Engine/Driveshaft/Brakes/Suspension/Steering)` | int | repairTime[0..6] | minutes for a full repair |

## data/language/language.ini

Reader: LoadLanguageList 0x404d50. Keys: `g_languageKeys` (61). At most 20 languages; all 61 keys must exist even when unused.

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `NumLanguages` | int | g_languageCount | 1..20 |
| `LanguageName<01-20>` | string | g_languageNames[i] | <name> of language_<name>.txt |
| `LanguageInitials<01-20>` | string | g_languageInitials[i] | three letters of the speech files |
| `LanguageId<01-20>` | int | g_languageIds[i] | Windows primary language id; picks the first language |

## Menu layouts

Rectangles on a 1024 x 768 screen: the text of each menu line, and the arrows left (`Arrow1`) and right (`Arrow2`) of its value. Every key holds two
floats, x and y in pixels, one key for each of two opposite corners. The program scales them with `g_screenScaleX` and `g_screenScaleY`.

### data/extras/mainmenu.ini

Reader: src/game.cpp. Keys: `g_mainMenuKeys` (14).

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `(Rally/Arcade/Network/Options/HighScore/Replay/Quit)Text_(UpperLeft/LowerRight)` | 2 floats | rectangles | text |

### data/extras/racemenu.ini

Reader: src/race_options_menu.cpp. Keys: `g_raceMenuKeys` (26).

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `(Units/GhostCar/Wildlife/PaceNotes/Back)Text_(UpperLeft/LowerRight)` | 2 floats | rectangles | text |
| `(Units/GhostCar/Wildlife/PaceNotes)Arrow[12]_(UpperLeft/LowerRight)` | 2 floats | rectangles | arrows |

### data/extras/soundmenu.ini

Reader: src/sound_menu.cpp. Keys: `g_soundMenuKeys` (34).

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `(Engine/SoundEffects/Speech/Music/MenuMusic/Comments/Back)Text_(UpperLeft/LowerRight)` | 2 floats | rectangles | text |
| `(Engine/SoundEffects/Speech/Music/MenuMusic)Arrow[12]_(UpperLeft/LowerRight)` | 2 floats | rectangles | arrows |

### data/menu/gamemodemenu.ini

Reader: src/game_mode_menu.cpp. Keys: `g_gameMenuKeys` (10).

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `(Championship/SingleRace/SingleStage/TimeTrial/Back)Text_(UpperLeft/LowerRight)` | 2 floats | rectangles | text |

### data/menu/gamesettingsmenu.ini

Reader: src/game_settings_menu.cpp. Keys: `g_gameSettingsMenuKeys` (24).

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `(Players/Difficulty/Laps/LoadGame/Continue/Back)Text_(UpperLeft/LowerRight)` | 2 floats | rectangles | text |
| `(Players/Difficulty/Laps)Arrow[12]_(UpperLeft/LowerRight)` | 2 floats | rectangles | arrows |

### data/menu/graphicsmenu.ini

Reader: src/graphics_menu.cpp. Keys: `g_graphicsMenuKeys` (50).

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `(ViewDistance/TrackDetail/AlphaBlending/Fog/Reflections/EffectDetail/ShadowDetail/OpponentDetail/Back)Text_(UpperLeft/LowerRight)` | 2 floats | rectangles | text |
| `(ViewDistance/TrackDetail/AlphaBlending/Fog/Reflections/EffectDetail/ShadowDetail/OpponentDetail)Arrow[12]_(UpperLeft/LowerRight)` | 2 floats | rectangles | arrows |

### data/menu/controlmenu.ini

Reader: src/control_menu.cpp. Keys: `g_controlMenuKeys` (28).

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `(ConfigureControllers/ForceFeedbackState/ForceFeedbackLevel/SaturationLevel/DeadzoneLevel/Back)Text_(UpperLeft/LowerRight)` | 2 floats | rectangles | text |
| `(ForceFeedbackState/ForceFeedbackLevel/SaturationLevel/DeadzoneLevel)Arrow[12]_(UpperLeft/LowerRight)` | 2 floats | rectangles | arrows |

### data/menu/optionsmenu.ini

Reader: src/menu_manager.cpp. Keys: `g_optionsMenuKeys` (12).

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `(Race/Graphics/SoundAndMusic/Controls/Multiplayer/Back)Text_(UpperLeft/LowerRight)` | 2 floats | rectangles | text |

### data/menu/carmenu.ini

Reader: src/car_select_menu.cpp. Keys: `g_carMenuKeys` (16).

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `(CarSelection/TransmissionSelection/Continue/Back)Text_(UpperLeft/LowerRight)` | 2 floats | rectangles | text |
| `(CarSelection/TransmissionSelection)Arrow[12]_(UpperLeft/LowerRight)` | 2 floats | rectangles | arrows |

### data/menu/rallymenu.ini

Reader: src/track_select_menu.cpp. Keys: `g_rallyMenuKeys` (16).

| Key | Type | Field | Unit and meaning |
|---|---|---|---|
| `(Country/SpecialStage/Continue/Back)Text_(UpperLeft/LowerRight)` | 2 floats | rectangles | text |
| `(Country/SpecialStage)Arrow[12]_(UpperLeft/LowerRight)` | 2 floats | rectangles | arrows |

## Shipped files that version 1.01 does not read

- `data/menu/mainmenu.ini`, `racemenu.ini`, `soundmenu.ini`: the files of version 1.00, replaced by those in `data/extras/`.
- `data/menu/trackmenu.ini`, `data/tracks/track1/data/soundset1.ini`, three `settings.txt` in cars 11, 12 and 16, and all `cars/car_<N>/ai.ini`.
