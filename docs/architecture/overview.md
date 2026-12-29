# How the program is built up

This repository holds the C++ source of Rally Trophy 1.01, written back from the shipped program so that the original compiler turns it into the same machine code. This page is the entrance: what the parts of the program are and where to read about them.

## The program in short

Rally Trophy is one Windows program of about 770 KB of game code, written in C++ and compiled with Visual C++ 6. It has three layers:

```text
game            menus, races, cars, stages, computer drivers, effects        units 1 to 118
engine library  files, geometry, scene tree, models, textures, fonts, input  units 119 to 157
libraries       C++ runtime, zlib, Miles, Bink, DirectX, renderer DLL
```

- **`WinMain`** opens the window, starts the subsystems and makes one object, **`Game`**. `Game` holds the menu screens and the main menu loop.
- To race, `Game` makes a **race mode** (rally, arcade, network or replay) with its **players**, and hands it to **`RaceSession`** once for each stage.
- `RaceSession` loads the **`Stage`**, runs the frame loop, and calls the race mode in each frame. The mode moves the **cars**, whose physics advance in steps of 4 ms (with exceptions in network games, see [main-loop.md](../behaviour/main-loop.md)).
- Everything visible in the 3D world is a node of a scene tree. A list of the visible nodes is drawn through the **renderer**, a DLL behind one C++ interface.

## Pages

| Page | Question |
|---|---|
| [modules.md](modules.md) | Which files belong together, what is each file for, who calls whom? |
| [objects.md](objects.md) | What are the big objects, how long do they live, who deletes them? Class hierarchies, globals, caches |
| [libraries.md](libraries.md) | What is not game code? |
| [How the game behaves](../behaviour/README.md) | What does it compute? |
| [File formats](../formats/README.md) | What does it read and write? |

## A way through the source

1. [winmain.cpp](../../src/winmain.cpp): `WinMain`, `OpenWindowAndCreateSubsystems`, `RunGameFlow`.
2. [game.cpp](../../src/game.cpp): `Game::Run`, then `Game::StartRace`.
3. [race_session.cpp](../../src/race_session.cpp): `RaceSession::Run`, then `RaceSession::RaceLoop`. With [main-loop.md](../behaviour/main-loop.md) beside it.
4. [ghost_race.cpp](../../src/ghost_race.cpp): `GhostRace::Update`, a short race mode.
5. [car_physics.cpp](../../src/car_physics.cpp): `Car::Update` and `Car::PhysicsStep`. With [car-physics.md](../behaviour/car-physics.md).
6. [scene_object.cpp](../../src/scene_object.cpp) and [draw_context.cpp](../../src/draw_context.cpp): how a frame is drawn.

## What is certain and what is not

- **The code is certain.** A function counts as done when its compiled bytes equal the original's. The state is in [PROGRESS-REPORT.md](../../analysis/PROGRESS-REPORT.md).
- **The names are ours**, those of files, classes, functions and variables, apart from the names of library functions. A function is identified by its address, which stands above it in the source.
- **The division into files is the original's**, as far as it could be found: the borders of the C++ files are known, their names are not. See [modules.md](modules.md#how-to-read-the-tables).
- How the pages mark what is inferred or not checked is explained in [docs/behaviour](../behaviour/README.md#how-to-read-the-statements).

## Scope

The project covers the game's own code. Left out are the copy protection and the libraries of other makers, except the CD-key sources and zlib, which are compiled into the program.

How the work is done (compiler, matching, tools) is in [`analysis/`](../../analysis/README.md), first of all [NOTES.md](../../analysis/NOTES.md) and [linking.md](../../analysis/linking.md).
