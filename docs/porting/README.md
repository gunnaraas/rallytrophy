# Porting guide

For a programmer who wants to write Rally Trophy again for other systems (the plan is Rust) and does not know this project. The C++ in
[`src/`](../../src) compiles to the machine code of version 1.01, so it is the specification. This guide says where to look and what is easy to get wrong.

| File | Contents |
|---|---|
| [main-loop.md](main-loop.md) | Start of the program, frame, 4 ms simulation step, clock, pause, order of all updates |
| [determinism.md](determinism.md) | What makes a replay or ghost run the same: floating point, `rand()`, frame rate |
| [car-physics.md](car-physics.md) | Forces, tyres, drivetrain, suspension, collision, damage as formulas |
| [ai.md](ai.md) | How the computer drivers follow the track |
| [render-device.md](render-device.md) | The renderer interface: calls, states, materials, vertex formats, shaders |
| [platform.md](platform.md) | Input, force feedback, sound, video, network, registry, files, window |
| [quirks.md](quirks.md) | Bugs and oddities of the original: keep or fix |

File formats are in [docs/formats](../formats/README.md), including network messages, replays and save games.

## How to read the statements

- No mark: read in the source, and for the physics formulas read twice.
- **(DLL)**: read in the disassembly of the renderer `bbdx8.dll` version **1.00**. The game is 1.01 and its table of functions has two more entries,
  so the 1.01 DLL may differ in details.
- **(inferred)**: follows from other facts, not seen directly.
- **(API)**: general knowledge of Windows, Direct3D 8 or the Intel processor manuals, not something this repository proves.
- **(not checked)**: open.

Names are those of the source. Some are guesses, and a few are wrong; [quirks.md](quirks.md#misleading-names) lists the ones that mislead.

## The seven things to know first

1. The physics always advance in steps of 4 ms, whatever the frame rate. Network races are the exception.
2. During a race the x87 unit works with **24-bit precision**. Plain `f32` arithmetic in the original order gives the same results; `f64` does not.
   Only a few places with `sin`, `atan`, `pow` and `exp` need care.
3. Replays and ghosts store the full state of the car about every 40 ms and run the physics between. An error cannot grow for longer than that.
4. One `rand()` serves drivers, damage, smoke, rain and sounds, seeded from the clock. A race against the computer never repeats itself.
5. The compiler may reorder sums. The C++ gives the formula, but the order of the additions must come from the machine code when bits matter.
6. The game draws through one interface of about 60 used calls. Materials are Direct3D 8 fixed-function states or effect files.
7. The original trusts every length and index in files and network messages. A port must check them.

## Suggested order of work

1. Readers for the formats (test: [tools/formats](../../tools/formats)).
2. Vector, matrix and quaternion functions in `f32`, then `CarBody`, `Wheel`, `Drivetrain`, `Car` without damage.
3. A test that runs the same inputs through the original code and the port and compares every 4 ms step.
4. Renderer with fixed-function materials, then effects, shadows and reflections.
5. Sound, menus, AI, replay, network.

This order is advice, not a fact about the original.
