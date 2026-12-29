# What makes a replay run the same

## Floating point

### The mode

`SaveFpuControlWord` in [fpu_control.cpp](../../src/fpu_control.cpp) saves the control word and clears bits 8 and 9. This gives **24-bit precision**, round to nearest,
exceptions masked. (Older comments there spoke of 64-bit precision; the constant says otherwise.) `WinMain` calls it at
the start, and [render_plugin_loader.cpp](../../src/render_plugin_loader.cpp) again after loading the renderer.

The renderer creates the Direct3D device without the flag that preserves the floating-point mode (DLL), and Direct3D 8 then sets single precision itself (API).

`GetFpuControlWord` also **reloads the word saved at the start**, probably 53-bit precision, the default of the C runtime (inferred). `SetFpuControlWord`
returns to 24 bits. The sections between the two calls:

- the `Stage` constructor ([stage.cpp](../../src/stage.cpp)): configuration, models, collision tree, cells;
- `MeshModel::ComputeBoundsAndSphere`, `ModelObject::UpdateBounds`, `SceneNode::UpdateBounds`;
- the end of the program.

Static tables such as `FastMathTables` ([fpu_control.cpp](../../src/fpu_control.cpp)) are filled before `WinMain`, so also at the startup precision (inferred).

### What this means

| Operation at 24-bit precision | Result |
|---|---|
| add, subtract, multiply, divide, square root | rounded once to 24 bits, the same as `f32` (API); only the exponent range is larger |
| load of a `float` or `double` | exact, not rounded |
| `sin`, `cos`, `atan`, `log2`, `2^x-1` | **not** rounded to 24 bits: up to 64 bits remain until the next operation or store (API) |
| `float` to `int` with a cast (`_ftol`) | toward zero |
| `FloatToInt` in [float_to_int.h](../../include/float_to_int.h) (`fistp`) | to nearest, ties to even |

So most of the race code computes with 24 bits (`f32` below), not with the 80 bits of the registers, and the result depends on the order of the operations in the machine code.
Calculating in 53 bits (`f64`) gives other bits.

A calculation with the real x87 instructions at this control word, one million random inputs each, against the same expressions in `f32` and `f64`:

| Expression | `f32` functions | `f64` functions, each next operation rounded to `f32` | all in `f64`, rounded at the end |
|---|---|---|---|
| `sqrt(dot(a,b)/c)` | 0 % differ | - | 22 % differ |
| tyre curve, aligning torque | 47 % differ | 0 differ | 84 % differ |
| tyre curve, combined grip | 19 % differ | 0 differ | 20 % differ |

The differences are in the last bits. The third column shows what the processor does: `sin`, `atan` and so on keep more than 24 bits, and the next multiplication or addition
rounds once to 24. It is evidence from samples, not a proof.
Range: results smaller than the smallest normal `f32` stay normal inside the x87. No such case is known in the physics; this was not tested.

### Places in the physics with more than 24 bits

Found by a program that follows every x87 value through the machine code of the race functions. "Clean" means every value used in arithmetic was rounded before.

| Function | File | Expression |
|---|---|---|
| `Pacejka` | [wheel.cpp](../../src/wheel.cpp) | `atan(bx) * E`, `C * atan(y)` into `sin`, `sin(..) * D` |
| `Wheel::UpdateForces` | [wheel.cpp](../../src/wheel.cpp) | `2 * atan(L / latStiffnessLoad)` into `sin`, times `latStiffnessMax`; `cos(comb * 0.5) * (0.5 - ratio * 0.5)`; `sin(alpha) * latForce` |
| `Car::PhysicsStep` | [car_physics.cpp](../../src/car_physics.cpp) | the `exp` of the ground effect, below |
| `Car::UpdateSteering` | [car_physics.cpp](../../src/car_physics.cpp) | `pow(1 - tireCenteringSpeed, dt) * steerAnalog`; products of `sin` and `cos` of the wheel angles; `atan` of the rear axle minus the camber |
| `CarBody::IntegrateRotation` | [car_body.cpp](../../src/car_body.cpp) | only a comparison of the length with the doubles 0.9999 and 1.0001 |

`exp(x)` is inlined as `z = f32(x * log2(e))`, `i = round(z)`, `m = 2^(z-i) - 1`, `f32(m + 1) * 2^i`. The rounding of `z` makes it less exact than a library `exp`.

Clean: suspension, wheel contact, wheel spin, drivetrain, integration, collision with stage and cars, triangle tests, path following of the AI (one division
undecided). Outside the physics, unrounded values also occur in force feedback (`CarInput::Update`), the animals, rotation matrices from
angles (`SceneTransform::FromEuler`, `FromAxisAngle`; the AI's obstacle test uses one), the follow camera ([cameras.md](cameras.md)) and the drawn wheel angle. They do not act on the car except through the AI.

`pow` comes from the C runtime. That its result equals a correctly rounded `f64` `pow` is not checked.

### Order of sums

The compiler reorders sums and products of `float`. Example: the sum of the four `groundClearance` values in `PhysicsStep` runs in the machine code from the last wheel to the first,
`((q3 + q2) + q1) + q0`. `tools/x87check.py --sym` prints each expression
as the machine evaluates it. Blocks written in assembler in the source (matrix times vector, cross product) already show the true order.

Comparisons with zero are often done on the integer bits of the number, so `-0.0` counts as negative (`& 0x80000000` in the source).

## `rand()`

One generator of the C runtime with results 0 to 32767, seeded in `WinMain` with `srand(timeGetTime())`. In network games a library seeds it again from the clock: when a session is hosted (`NetSession::Start`) and when the
client answers the host. The sequence is the usual one of Microsoft's runtime (its two constants are in the executable):
`s = s * 214013 + 2531011; result = (s >> 16) & 0x7fff`.

| Who draws | Effect on the race |
|---|---|
| [ai_driver.cpp](../../src/ai_driver.cpp): start offset (one draw for each driver, and one for the human in arcade races), wander of steering and throttle | yes |
| [car_damage.cpp](../../src/car_damage.cpp) `ProcessContacts`: which part breaks | yes |
| [single_race.cpp](../../src/single_race.cpp), [net_race.cpp](../../src/net_race.cpp): order on the grid | yes |
| [player.cpp](../../src/player.cpp) `SimulateStageTimes`: times of drivers not in the race | results only |
| [stage_animals.cpp](../../src/stage_animals.cpp) | small |
| [net_race.cpp](../../src/net_race.cpp) `RandomName`: letters for the key test of a player | none |
| particles, smoke, spray, rain, snow, car animation (shaking steering wheel), sounds, speech, videos | drawing and sound only |
| [view_manager.cpp](../../src/view_manager.cpp): automatic camera without a stage camera near | drawing only |
| [scene_sphere.cpp](../../src/scene_sphere.cpp): order of the points for the bounding sphere of a mesh, at loading | tiny: the sphere can differ in the last bits (inferred) |

All share one stream, and the drawing code takes a number of values that depends on the frame rate. So the values the AI and the damage get cannot be repeated,
and nothing in the game relies on it: a race with computer drivers or damage is not repeatable.

## Replays and ghosts

Recording: [rec_pool.cpp](../../src/rec_pool.cpp), formats [recorder.md](../formats/recorder.md) and [replay.md](../formats/replay.md).

- A sample is taken when at least 40 ms have passed, that is every 10 steps.
- At a sample `Car::SetState` ([car_state.cpp](../../src/car_state.cpp)) **replaces** the state. Position, rotation, momentum and angular momentum are full `f32`. Throttle, brake, handbrake and clutch are bytes (`value * 255`),
  steering a byte (`value * 127 + 128`), wheel spin and spring speed 16-bit numbers (`value * 255`, at most ±32767), spring travel a byte (share of the full travel), engine speed a whole number. All rounded to nearest.
- `SetState` is called only when the clock **equals** the time of the sample ([rec_pool.cpp](../../src/rec_pool.cpp) `RecPool::Push`). With steps of 4 ms from the same start this is always so. A drive recorded in a
  network race can hold times that are no multiple of 4 ([main-loop.md](main-loop.md#network-races)); playback then passes such a sample and uses its controls only (inferred).
- Between samples the controls are interpolated and the normal physics run.

So playback in the original is itself not equal to the race, because of the rounded values, and errors last at most until the next sample that is set.

Damage in a replay comes from the contacts found during playback plus the recorded state. The random choice of broken parts can differ (inferred).

## Frame rate

The step is fixed, but these happen once per frame and so depend on the frame rate: reading the controls, their ramps for keyboards, `BeginFrame` and `EndFrame`, wrong-way and damage messages, and the number of `rand()` calls.

## Uninitialised values

- `ObstacleSideDeviation` and `AvoidObstacles` in [ai_obstacles.cpp](../../src/ai_obstacles.cpp) can read values never set.
- `operator*(Vec3, SceneTransform)` in [scene_transform.cpp](../../src/scene_transform.cpp) multiplies with words of the stack instead of the matrix. The AI's obstacle test uses it.
  Which words these are: [ai.md](ai.md#the-broken-rotation).

Details in [quirks.md](quirks.md). No use of uninitialised values was found in the car physics; it was read, not run under a checker.
