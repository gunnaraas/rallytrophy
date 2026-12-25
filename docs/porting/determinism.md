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

So the often heard "x87 needs 80 bits" is not true for this game's race code. A port uses `f32`:

- the same order of operations as the machine code;
- no fused multiply-add, no fast-math, no regrouping. Rust does none of these on its own;
- **not `f64`**: wider intermediate results give other bits.

A calculation with the real x87 instructions at this control word, one million random inputs each, against portable code:

| Expression | `f32` functions | `f64` functions, each next operation rounded to `f32` | all in `f64`, rounded at the end |
|---|---|---|---|
| `sqrt(dot(a,b)/c)` | 0 % differ | - | 22 % differ |
| tyre curve, aligning torque | 47 % differ | 0 differ | 84 % differ |
| tyre curve, combined grip | 19 % differ | 0 differ | 20 % differ |

The differences are in the last bits. The third column is the recipe: compute `sin`, `atan` and so on in `f64`, do the next multiplication or addition in `f64` too, then
round to `f32`. It is evidence from samples, not a proof: the processor's functions and a library may still differ in a rare case.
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

`exp(x)` is inlined as `z = f32(x * log2(e))`, `i = round(z)`, `m = 2^(z-i) - 1`, `f32(m + 1) * 2^i`. The rounding of `z` makes it less exact than a library `exp`:
port these steps, not the call.

Clean: suspension, wheel contact, wheel spin, drivetrain, integration, collision with stage and cars, triangle tests, path following of the AI (one division
undecided). Outside the physics, unrounded values also occur in force feedback (`CarInput::Update`), the animals, rotation matrices from
angles (`SceneTransform::FromEuler`, `FromAxisAngle`; the AI's obstacle test uses one), the follow camera and the drawn wheel angle. They do not act on the car except through the AI.

`pow` comes from the C runtime. That its result equals a correctly rounded `f64` `pow` is not checked.

### Order of sums

The compiler reorders sums and products of `float`. Example: the sum of the four `groundClearance` values in `PhysicsStep` runs in the machine code from the last wheel to the first,
`((q3 + q2) + q1) + q0`. For equal bits take the order from the executable; `tools/x87check.py --sym` prints each expression
as the machine evaluates it. Blocks written in assembler in the source (matrix times vector, cross product) already show the true order.

Comparisons with zero are often done on the integer bits of the number, so `-0.0` counts as negative. Look for `& 0x80000000` in the source.

## `rand()`

One generator of the C runtime with results 0 to 32767, seeded once from the clock. The sequence is the usual one of Microsoft's runtime (its two constants are in the executable):
`s = s * 214013 + 2531011; result = (s >> 16) & 0x7fff`.

| Who draws | Effect on the race |
|---|---|
| [ai_driver.cpp](../../src/ai_driver.cpp): start offset, wander of steering and throttle | yes |
| [car_damage.cpp](../../src/car_damage.cpp) `ProcessContacts`: which part breaks | yes |
| [single_race.cpp](../../src/single_race.cpp), [net_race.cpp](../../src/net_race.cpp): order on the grid | yes |
| [player.cpp](../../src/player.cpp) `SimulateStageTimes`: times of drivers not in the race | results only |
| [stage_animals.cpp](../../src/stage_animals.cpp) | small |
| particles, smoke, spray, rain, snow, car animation, sounds, speech, camera, videos | drawing and sound only |

All share one stream, and the drawing code takes a number of values that depends on the frame rate. So the values the AI and the damage get cannot be repeated,
and nothing in the original relies on it. A port should give each group its own generator; the simulation then becomes repeatable, which the original is not.

## Replays and ghosts

Recording: [rec_pool.cpp](../../src/rec_pool.cpp), formats [recorder.md](../formats/recorder.md) and [replay.md](../formats/replay.md).

- A sample is taken when at least 40 ms have passed, that is every 10 steps.
- At a sample `Car::SetState` ([car_state.cpp](../../src/car_state.cpp)) **replaces** the state. Position, rotation, momentum and angular momentum are full `f32`. Controls are bytes, wheel spin and
  spring speed 16-bit numbers, spring travel a byte, engine speed a whole number.
- Between samples the controls are interpolated and the normal physics run.

So playback in the original is itself not equal to the race, because of the rounded values, and errors last at most until the next sample.
An `f32` port with ordinary functions stays within that window: its difference comes from the last bits over ten steps (inferred, not measured).

Damage in a replay comes from the contacts found during playback plus the recorded state. The random choice of broken parts can differ (inferred).

## Frame rate

The step is fixed, but these happen once per frame and so depend on the frame rate: reading the controls, their ramps for keyboards, `BeginFrame` and `EndFrame`, wrong-way and damage messages, and the number of `rand()` calls.

## Uninitialised values

- `ObstacleSideDistance` and `AvoidObstacles` in [ai_obstacles.cpp](../../src/ai_obstacles.cpp) can read values never set.
- `operator*(Vec3, SceneTransform)` in [scene_transform.cpp](../../src/scene_transform.cpp) multiplies with words of the stack instead of the matrix. The AI's obstacle test uses it.

Details in [quirks.md](quirks.md). No use of uninitialised values was found in the car physics; it was read, not run under a checker.

## What a port must do

| Goal | Needed |
|---|---|
| Play old replays and ghosts well | `f32` everywhere, 4 ms step, state reset at samples. Library functions are good enough (inferred) |
| Same bits as the original per step | also: order of operations from the machine code, `f64` functions with the rounding above, the inlined `exp` |
| Same bits on all systems of the port | one software implementation of `sin`, `cos`, `atan`, `pow` in the program, not the system's |

Emulating 80-bit numbers is not needed for the first two, apart from rare cases as said above.
