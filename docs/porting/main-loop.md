# Main loop and timing

## Start

`WinMain` in [winmain.cpp](../../src/winmain.cpp):

1. `srand(timeGetTime())`: the only seed in the program.
2. Creates or opens the registry key, stores the install path, reads the command line (`setup`, `/s`, `/r`).
3. `SaveFpuControlWord()`: sets the floating-point mode ([determinism.md](determinism.md)).
4. Language list, `data/device.cfg`, `data/options.cfg`.
5. `RunSetup`: loads the renderer DLL and shows the setup dialog if needed; `SelectDevice`; `OpenWindowAndCreateSubsystems`.
6. `AutoDetectDetail` if there were no valid options: detail 0 to 4 from the abilities and memory of the card.
7. `RunGameFlow`: a start from a lobby goes to the network race; otherwise logos and intro (left mouse button, Esc, Return or Space skips), then `Game::Run`
   with menus and races ([game.cpp](../../src/game.cpp)), then the options are saved.

Errors are C++ exceptions. `WinMain` shows the text in a message box and ends.

## Clock

[timer.cpp](../../src/timer.cpp) uses `timeGetTime` after `timeBeginPeriod`: whole milliseconds. `m_delta` is the time since the last update in ms.
`rdtsc` (`GetCycles`) is used for measurement only.

There is **no frame limiter in a race**. If less than one step has passed the loop starts again at once, so it uses a full processor core.
`LimitFrameRate` ([winmain_preinit.cpp](../../src/winmain_preinit.cpp)) sleeps about the given number of microseconds. Only the videos call it, with 500, while no new picture is ready.

## One pass of `RaceSession::RaceLoop`

[race_session.cpp](../../src/race_session.cpp). Order:

1. `PumpMessages`; leave if the program must quit. If a restart is pending, `m_mode->Reset`.
2. `g_game->Update()`.
3. Window not active: pause, volume 0, effects off. Outside network games the loop waits here.
4. Replay commands: 0 restart, 1 normal, 2 pause, 3 slow, 4 fast. Esc opens the in-game menu. Co-driver speech.
5. Time:

       elapsed = clock delta in ms        (video output: 1000 / m_fps)
       chunk   = 4                        (slow replay: 16)
       total   = rest + elapsed
       if total < chunk: next pass        (nothing is drawn)
       rest    = total % chunk
       dt      = total - rest
       slow replay: dt >>= 2              fast replay: dt <<= 2

   There is no upper limit: after a stall of two seconds the game computes 500 steps at once.
6. `stage->UpdateAmbient(dt)`; end of the demo; clear depth; camera keys; camera and reset buttons. A reset needs a running race, at least 1000 ms and a speed of at most 1 m/s.
7. If not paused: `m_input->Update(car, dt, frozen)`. The controls are read **once per frame**, not once per step.
8. If not paused, or in a network game: `m_mode->Update(dt)`, the simulation below.
9. Camera matrices, visible cells, fog and light, mirror camera, `m_mode->DrawCars`.
10. `BeginScene`; sky; sounds of the cars (`UpdateSounds(dt)`); shadows; opaque and transparent objects; lights; name tags; flush; rain or snow; flush; sun flare
    (`UpdateSky`); mirror, gauges, messages; countdown; overlay of the mode; menu for the current state; `EndScene`.
11. F12 screenshot; `Present`.
12. About every 64 ms: listener and `g_soundSystem->Update`.
13. Key flags cleared. The race ends 3500 ms after the finish, 5000 ms after a wreck.

Overlay states: 0 driving, 1 in-game menu, 2 replay bar, 3 rally summary, 4 stage results, 5 total results, 6 points, 7 waiting for players, 8 awards,
9 pause and end of race, 10 game over, 11 name entry.

## The simulation: `m_mode->Update(dt)`

`SingleRace::Update` in [single_race.cpp](../../src/single_race.cpp):

    clear finished ghosting; time += dt        (starts at -3000 ms; cars are frozen while time < 0)
    every car: BeginFrame
    for done = 0; done < dt; done += step:
        step = min(4, dt - done)
        for every player:
            UpdateAI(step, local ? 1 : 0)      (not in a replay)
            car->Update(step)
        for every pair of cars: CollideWithCar
        stage->StepElements(step)              (loose signs and posts)
        for every car: ApplyCarCollisions
    every car: EndFrame

| Mode | File | Differences |
|---|---|---|
| Single race, championship | [single_race.cpp](../../src/single_race.cpp) | as above |
| Replay | [replay_race.cpp](../../src/replay_race.cpp) | no AI; the cars are driven by the recording; animals from the recording |
| Time trial with ghost | [ghost_race.cpp](../../src/ghost_race.cpp) | local car, then ghost car; the two never collide |
| Network | [net_race.cpp](../../src/net_race.cpp) | below |

A new race starts with 10 warm-up steps. A car placed after a reset passes through others until it has been 5000 ms and they do not overlap.

### `Car::Update(dt)`

[car_physics.cpp](../../src/car_physics.cpp), once per step:

1. Computer drivers: automatic gear choice. `dt` in seconds and its inverse are stored in the car.
2. In a replay the recorder sets state or controls. Every 16 ms the steering goes into a ring of 8 values.
3. `UpdatePointVelocities`, `PhysicsStep` ([car-physics.md](car-physics.md)), acceleration from the change of velocity.
4. Spring points, checkpoints (local car, not in a replay), race time, `UpdateSteering`, follow camera.
5. Surface under the wheels, effects every 20 ms, tyre tracks, `ProcessContacts` (damage; not for a ghost).
6. Local car: top speed, surface sound, stuck detection.

The follow camera runs inside the simulation step, so it moves in 4 ms steps too.

## Network races

`NetRace::Update` receives messages and corrects the race clock with an average of 8 offsets. The correction can make `dt` no multiple of 4; the last step is then
1 to 3 ms. The local car is simulated as usual. Another player's car is moved in [player.cpp](../../src/player.cpp) (`ApplyReceivedSamples`):

- the newest state that is not in the future is set with `Car::SetState`;
- the car is then simulated up to now, at most 300 ms, in steps of 4, 8 or 12 ms, longer steps for a longer gap;
- a player with too much delay is made a ghost, and in the worst state is not simulated. The limits are 250 and 450 ms of ping, 300 and 500 ms of silence.

The car state is sent every 100 ms, the exact state with damage every second. Layouts: [network.md](../formats/network.md).

## Advice for a port

- Keep the 4 ms step, the integer milliseconds and the rest that is carried over.
- Read the controls once per frame and feed the same values to every step of that frame. Record at the step level if a test must repeat exactly.
- Sleep or wait for the display instead of the busy loop, and limit `dt` after a stall. Both change nothing inside a step.
- Smooth motion above 250 pictures per second needs interpolation when drawing. The original has none.
