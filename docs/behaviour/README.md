# How the game behaves

What Rally Trophy 1.01 does, for a reader who does not know the source. The C++ in [`src/`](../../src) compiles to the machine code of version 1.01, so it is the evidence; these pages say
what it computes and where to look.

| File | Contents |
|---|---|
| [main-loop.md](main-loop.md) | Start of the program, frame, 4 ms simulation step, clock, pause, order of all updates |
| [determinism.md](determinism.md) | What makes a replay or ghost run the same: floating point, `rand()`, frame rate |
| [car-physics.md](car-physics.md) | Forces, tyres, drivetrain, suspension, setups, collision and damage as formulas |
| [race-rules.md](race-rules.md) | Start, splits, reset to the track, wrong way, break down, ranking, values on the screen, flow of each mode |
| [career.md](career.md) | Championship, computed times of the opponents, points, unlocking, service, saving, records |
| [ai.md](ai.md) | How the computer drivers follow the track |
| [stage.md](stage.md) | Loading a stage, its grid, what is drawn, water, animals, city lights, collision mesh and ground queries |
| [effects.md](effects.md) | Particles, tyre marks, dirt, rain, snow, lamps, shadow of the car, reflections, sun |
| [hud.md](hud.md) | What is drawn over the picture during a race and in a replay: places, sizes, scaling, pace notes |
| [cameras.md](cameras.md) | Views, smoothing, automatic and track cameras, mirror |
| [render-device.md](render-device.md) | The renderer interface: calls, states, materials, vertex formats, shaders |
| [menus.md](menus.md) | Front end: how a screen runs, keys and repeat, fonts, every screen and option, the way from the menu to the race |
| [sound.md](sound.md) | Voices and priorities, volumes, engine, surfaces, impacts, co-driver, music |
| [network.md](network.md) | Session, lobby, player states, traffic, clock, who decides what, leaving and disconnects |
| [platform.md](platform.md) | Input, force feedback, sound, video, network, registry, files, window |
| [quirks.md](quirks.md) | Bugs and oddities, and names that mislead |

File formats are in [docs/formats](../formats/README.md), including network messages, replays and save games.

## How to read the statements

- No mark: read in the source.
- **(DLL)**: read in the disassembly of the renderer `bbdx8.dll` version **1.00**. The game is 1.01 and its table of functions has two more entries,
  so the 1.01 DLL may differ in details.
- **(inferred)**: follows from other facts, not seen directly.
- **(API)**: general knowledge of Windows, Direct3D 8 or the Intel processor manuals, not something this repository proves.
- **(not checked)**: open.
- "Shipped" values are from the data files of version 1.00 unless the page says otherwise.

Names are those of the source. Some are guesses.

## The main facts

1. The physics advance in steps of 4 ms, whatever the frame rate. Exceptions: network races, and the settling of the car when it is placed.
2. During a race the x87 unit works with **24-bit precision**. Only a few places with `sin`, `atan`, `pow` and `exp` keep more bits.
3. Replays and ghosts store the full state of the car about every 40 ms and run the physics between.
4. One `rand()` serves drivers, damage, smoke, rain and sounds, seeded from the clock (in network games again by a library). A race against the computer never repeats itself.
5. The compiler may reorder sums. The C++ gives the formula, the machine code the order of the additions.
6. The game draws through one interface of about 60 used calls. Materials are Direct3D 8 fixed-function states or effect files.
7. The game trusts lengths and indexes in files and network messages.
