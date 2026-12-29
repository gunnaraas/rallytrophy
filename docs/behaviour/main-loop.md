# Main loop and timing

## Start

`WinMain` in [winmain.cpp](../../src/winmain.cpp):

1. `srand(timeGetTime())`. In network games the CD-key library calls `srand` again ([gcdkeyc.c](../../src/gcdkeyc.c), [gcdkeys.c](../../src/gcdkeys.c)).
2. Creates or opens the registry key, stores the install path, reads the command line: `setup` or `-setup` (the whole line) = only the setup dialog,
   `/s` = session records as well, `/r` = relay race ([career.md](career.md)).
3. `SaveFpuControlWord()`: sets the floating-point mode ([determinism.md](determinism.md)).
4. Deletes `data/highscores/sessionscores.hs`. Language list, `data/device.cfg`, `data/options.cfg`.
5. `RunSetup`: loads the renderer DLL and shows the setup dialog if needed; `SelectDevice`; `OpenWindowAndCreateSubsystems`.
6. `AutoDetectDetail` if there were no valid options. Memory in MB; "able" = bits 2 and 4 of the renderer's capabilities are both set:

   | able, > 128 | able, > 64 | able | not able, > 48 | not able, > 40 | else |
   |---|---|---|---|---|---|
   | 4 | 3 | 2 | 2 | 1 | 0 |

7. `RunGameFlow`: a start from a lobby goes to the network race; otherwise logos and intro (left mouse button, Esc, Return or Space skips), then `Game::Run`
   with menus and races ([game.cpp](../../src/game.cpp)), then the options are saved.

Errors are C++ exceptions. For `file_error`, `runtime_error`, `logic_error` and `exception`, `WinMain` shows the text in a message box and ends.
A thrown `char*` or `int` is thrown again after the shutdown and nothing catches it.

## Clock

[timer.cpp](../../src/timer.cpp) uses `timeGetTime` after `timeBeginPeriod`: whole milliseconds. `m_delta` is the time since the last update in ms.
`rdtsc` (`GetCycles`) is used for measurement only.

There is **no frame limiter in a race**. If less than one step has passed the loop starts again at once, so it uses a full processor core.
`LimitFrameRate` ([winmain_preinit.cpp](../../src/winmain_preinit.cpp)) adds up the given microseconds and sleeps when more than 1000 are owed. Only the videos
call it, with 500, while no new picture is ready.

## One pass of `RaceSession::RaceLoop`

[race_session.cpp](../../src/race_session.cpp). Order:

1. `PumpMessages`; leave if the program must quit. In the first pass `m_mode->Reset`.
2. `g_game->Update()`.
3. Window not active: pause, volume 0, force effects off, in-game menu opened. Outside network games the loop waits here; the first pass after the wait
   only updates the clock and sets `rest = 0`, so the waiting time is not simulated.
4. Replay commands: 0 restart (snapshot 0, `Reset`, normal speed), 1 normal, 2 pause, 3 slow, 4 fast. Esc opens the in-game menu, only in state 0.
   Co-driver speech: number 0x20 once when the race runs, 0x42 when the local player takes the lead. A lost network connection ends the race.
5. Time:

       elapsed = clock delta in ms        (video output: 1000 / m_fps)
       chunk   = 4                        (slow replay: 16)
       total   = rest + elapsed
       if total < chunk: next pass        (nothing is drawn)
       rest    = total % chunk
       dt      = total - rest
       slow replay: dt >>= 2              fast replay: dt <<= 2

   There is no upper limit: after a stall of two seconds with an active window the game computes 500 steps at once.
6. `stage->UpdateAmbient(dt)`; at the end of a recording the demo ends and a replay starts again; clear depth; camera keys; camera and reset buttons (not in a replay).
   A reset needs a running race, a race time of at least 1000 ms and a speed of at most 1 m/s.
7. If not paused and not a replay: `m_input->Update(car, dt, frozen)`. The controls are read **once per frame**, not once per step. After the end of the run
   (wreck) the throttle is set to 0.
8. If not paused, or in a network game: `m_mode->Update(dt)`, the simulation below. Not while a replay is paused (command 2).
9. Camera matrices, visible cells, fog and light, mirror camera, `m_mode->DrawCars`.
10. `BeginScene`, then in this order:
    1. sky; sounds of the cars (`UpdateSounds(dt)`);
    2. light and reflection of every car ([effects.md](effects.md#reflections); `Car::UpdateLighting`, called by `RaceMode::UpdateCarLighting`);
    3. `DrawViews`: solid objects, then the first flush of the queue;
    4. the simple car shadows (`Car::RenderShadow`, called by `RaceMode::DrawCarShadows`); name tags; flush;
    5. rain or snow (`UpdateWeather`); the rest of the queue (`FlushDrawLast`: transparent parts (inferred)); flush; sun flare (`UpdateSky`); flush;
    6. not in a replay and not after the end: mirror, gauges, co-driver message queue, "wrong way", damage message;
    7. not in a replay: countdown; then, not after the end: overlay of the mode (times, position);
    8. the menu of the current state; `EndScene`.
11. F12 screenshot; `Present`.
12. About every 64 ms of simulated time (the sum of `dt`): listener and `g_soundSystem->Update`.
13. Key flags cleared. The result screens start 3500 ms after the finish, the "game over" screen 5000 ms after a wreck; both count `dt`. The simulation goes on
    behind the screens.

Overlay states: 0 driving, 1 in-game menu, 2 replay bar, 3 rally summary, 4 stage results, 5 total results, 6 points, 7 waiting for players, 8 awards,
9 menu after the replay (continue, restart, quit), 10 game over, 11 choice of a slot to save the replay. The flow between them: [race-rules.md](race-rules.md).

## The simulation: `m_mode->Update(dt)`

`SingleRace::Update` in [single_race.cpp](../../src/single_race.cpp):

    clear finished ghosting; time += dt        (starts at -3000 ms)
    frozen = time < 0, or not running and not a replay
    every car: BeginFrame
    for done = 0; done < dt; done += step:
        step = min(4, dt - done)
        for every player:
            UpdateAI(step, local ? 1 : 0)      (not in a replay)
            car->Update(step)
        for every pair of cars that are no ghosts: CollideWithCar
        stage->StepElements(step)              (loose signs and posts)
        for every car: ApplyCarCollisions
    every car: EndFrame                        (finished computer cars become ghosts)
    if not running: time is set back           (the clock stands still, the physics do not)

`BeginFrame` and `EndFrame` run only if `dt > 0`. A frozen or finished car has its brake fully on (`skipInput`); the throttle still works, gear changes do not.

| Class | Used for ([game.cpp](../../src/game.cpp)) | Differences |
|---|---|---|
| `SingleRace` ([single_race.cpp](../../src/single_race.cpp)) | arcade: the player and five computer cars | as above |
| `GhostRace` ([ghost_race.cpp](../../src/ghost_race.cpp)) | championship, single rally, single stage, time trial, demo | only one car on the track, no `UpdateAI`; all steps of the local car, then all steps of the ghost; the two never collide; `Stage::UpdateAnimal` once per frame |
| `ReplayRace` ([replay_race.cpp](../../src/replay_race.cpp)) | saved replays | no AI; the cars are driven by the recording; `UpdateAnimal` from the recording |
| `NetRace` ([net_race.cpp](../../src/net_race.cpp)) | network | below |

The opponents of a championship never drive: their times are computed ([career.md](career.md)). A ghost car exists only in a time trial with the option switched on.

A new race waits until 10 calls of `Update` have passed **and** the start key was pressed (`warmupTicks`, `startReady`). These are frames, not 4 ms steps.
In an arcade or network race a car placed after a reset passes through others until 5000 ms have passed and it touches no other car.

### `Car::Update(dt)`

[car_physics.cpp](../../src/car_physics.cpp), once per step:

1. Computer drivers: automatic gear choice. `dt` in seconds and its inverse are stored in the car.
2. The recorder (`recorder.Push`): while recording it takes a sample, in a replay it sets state or controls. Every 16 ms the steering goes into a ring of 8 values.
3. `UpdatePointVelocities`, `PhysicsStep` ([car-physics.md](car-physics.md)), acceleration from the change of velocity.
4. Spring points, splits (local and computer cars, not in a replay), race time, `UpdateSteering`, follow camera (only the car the camera looks at).
5. Surface under the wheels; every 20 ms each: effects, tyre tracks (not for a transparent car), `ProcessContacts` (damage; not for a ghost car).
   All of this is skipped while a network car catches up.
6. Local car, not in a replay: top speed, surface sound (not when driving the wrong way), stuck detection.

The follow camera runs inside the simulation step, so it moves in 4 ms steps too.

## Network races

Session, lobby and messages: [network.md](network.md). `NetRace::Update` receives messages, then corrects the clock, then runs steps as `SingleRace` does. No AI.

- Clock: every 2000 ms the host looks at each other player. `offset` is the mean of the last 8 values "own time minus newest sample time" of that player, `frame` the mean of the host's last 8 frame times,
  `other` the same difference as the player itself reported it (message 1/1). `delta = |offset| - frame`, with the sign of `offset`. Only if `|offset| > frame` and `delta` and `other` have
  opposite signs, `half = (delta - other) >> 1` is computed; it is sent if `|half| > 20` ms, limited to ±300 ms. The client changes `dt` by at most `dt` per frame until the correction is used up. `dt` can then be no multiple of 4, and the last
  step has 1 to 3 ms. A small negative correction is applied wrongly at first ([net_race.cpp](../../src/net_race.cpp) `NetRace::Update`: the remainder doubles until it reaches `dt`).
- State 5 ("ready") is sent after 10 frames. The start is described in [race-rules.md](race-rules.md).

The local car is simulated as usual. Another player's car is moved in [player.cpp](../../src/player.cpp) (`ApplyReceivedSamples`) before the common steps:

- the newest state that is not in the future is set with `Car::SetState`;
- the car is then simulated up to now, at most 300 ms, in steps of 4 ms (gap below 80 ms), 8 ms (below 192 ms) or 12 ms;
- then it takes part in the common 4 ms steps, with controls interpolated between samples.

After 1000 ms of race time the age of the last sample decides, not a measured ping:

| Age of the last sample | Effect |
|---|---|
| > 250 ms, > 450 ms | connection icon, two levels; nothing else |
| > 300 ms | the car becomes a ghost (also when the other computer does not see us, or when the catch-up gap is above 300 ms) |
| > 500 ms | the car is also not simulated |
| > kick-out time (option, 500 to 3000 ms) | the host takes the player off its own list (`QueueRemoval`, `RemovePlayer`): not active, shown as removed. It does not cut the connection (`DestroyPeer`) and tells nobody |

The car state is sent when more than 100 ms have passed; once a second the damage (16 bytes) is added. Layouts: [network.md](../formats/network.md).
