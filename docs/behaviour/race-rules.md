# Race rules

How a race starts, runs and ends, and how the numbers on the screen are made. The frame around it is in [main-loop.md](main-loop.md), the career in
[career.md](career.md). "Shipped" values are from the files of the CD (version 1.00). Times are whole milliseconds, distances metres and speeds m/s unless noted.

## Modes

`g_race.gameMode`: 0 championship, 1 single rally, 2 single stage, 3 time trial. `arcadeMode` and `networkGame` are separate flags.

| | Rally (`GhostRace`) | Arcade (`SingleRace`) | Network (`NetRace`) | Saved replay (`ReplayRace`) |
|---|---|---|---|---|
| Cars on the track | the local player; the ghost in a time trial | player and 5 computer cars | all players | those of the file |
| Other results | computed times ([career.md](career.md)) | driven or estimated at the finish | driven | from the file |
| Laps | 1 | 3, 6 or 9 (option; `g_arcadeLapCounts`) | rally 1, arcade 3 | from the file |
| Damage | on | off | host's option | from the file |
| Several local players | up to 6, one after the other | no | no | no |

`Player::kind` says what a player is: 0 human, 1 computer driver on the track, 2 ghost, 3 computer driver with computed times only.

## Start

| Clock | What happens |
|---|---|
| -3000 | The clock stands. State 7, "Press ENTER to Start Race" (text 0x152). Physics already run, so the car settles on its springs |
| -3000 | Return pressed (`startReady`) and 10 frames done: `running` = 1, the clock starts, co-driver speech 0x20 |
| -3000 .. 999 | Countdown picture, one of four quarters per second: `second = (time + 3000) / 1000` |
| 0 | The cars are released |
| 1000 | `intro` = 0, the picture is gone; the reset button works from here |

Countdown picture `Data/Global/Overlay/CountDown.tga`, with `t` = part of the second (0..1), on a 1024 x 768 screen: a square of 64 x 64 around (512, 384) that grows
by `320 t` on every side; alpha `255 - round(255.5 t)`.

**There is no false start.** While `time < 0` the car has `skipInput` = 1: `Car::SetBrake` then sets the brake to 1.0 whatever the player does, and gear changes are ignored
([car_input.cpp](../../src/car_input.cpp)). The throttle works, so the engine can be revved.

Start places without start objects in the stage (constructor of `Stage`, [stage.cpp](../../src/stage.cpp)), as x, y, z:

| Slot | 0 | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|---|
| | 0, 5, 3 | 1.5, 5, 3 | -1.5, 5, 1 | 1.5, 5, -1 | -1.5, 5, -3 | 1.5, 5, -5 | -1.5, 5, -7 |

`Car::PlaceAt` then moves the car down onto the ground. Order on the grid:

- Arcade: random before the first race of a rally. Later the winner of the last race starts last: slot = number of cars - place + 1, or by championship rank.
- Network: random in the first race; later by total time, the leader last. In ghost mode all start at slot 0.

Network start: every client sends state 5 after 10 frames. When all active players have it, the host's Return starts the race. Each player waits
`largest latency - own latency` ms (at most 300; latency = half the round trip), so that all clocks start together; the first `dt` is the time since the start, rounded down to a multiple of 4.

## Splits, laps and the finish

`Car::UpdateSplits` in [car_checkpoints.cpp](../../src/car_checkpoints.cpp), every 4 ms step for local and computer cars. The gates are the split objects of the
stage; `splitsPerLap` is their number (10 in the shipped stages (inferred): the HUD and the computed times assume 10).

    gate = passed % splitsPerLap ; total = laps * splitsPerLap
    hit when  |car - gate.pos|² <= radius²
         and  0 <= (car - gate.start) . gate.dir  <= gate.length
         and  0 <= (car - gate.pos)   . gate.side <= 5.0
    time = race time at the end of the step, rounded down to 10 ms

- `radius` = 1.1 times the size of the gate object. Only the next gate counts, so gates cannot be skipped or taken in another order. There is no penalty for a missed gate; the race
  just does not go on.
- Lap time = this time minus the time at the end of the lap before.
- `Player::maxSpeed` = `sqrt(largest speed² so far) * 3.6` km/h. It is updated only at a gate.
- The last gate sets `finished` and stores the stage time.

After the finish the car brakes by itself (`skipInput`). 3500 ms later the result screens come. When the player finishes an arcade race, `SingleRace::FinishRace` gives each car
still driving an estimated time `total distance / distance driven * time`; this one is not rounded to 10 ms, and a car still at the start line can give a division by 0.

Co-driver after the finish: with chance 92/256 speech 0x21; else by `CommentTimes` {x, y, z} of the stage ([config-keys.md](../formats/config-keys.md)), compared with split 10:
faster than x one of 0x2c-0x2e, faster than y one of 0x26-0x2b, else one of 0x22-0x25. z is not used.

## Reset to the track

Reset points come from `data/reset<N>.bin` of the track ([stage-data.md](../formats/stage-data.md)); `ResetPoint` in the source. Once per frame `EndFrame` finds the nearest one;
if it is closer than 10 m it becomes the car's current point, and `distance to finish = track length - point.distance`.

**By button:** race running, `time >= 1000`, speed² <= 1.0, not in a replay.

**Automatic** (`Car::DetectStuck`, every step, local car). The first matching row sets the state; the car is reset when `stuckTime` passes the limit. Limits in seconds from
`data/settings/game.ini`:

| State | Condition | Key | Shipped |
|---|---|---|---|
| 4 | a wheel stands on a surface with `Reset` > 0 | `ResetTimeIllegal1`; `ResetTimeIllegal2` if a `Reset` is > 1 | 1.7; 0.5 |
| 1 | no wheel and no part of the body touches | `ResetTimeAir` | 5.0 |
| 2 | speed² < 1, the body touches, fewer than 4 wheels on surfaces 0..14 | `ResetTimeJam` | 1.0 |
| 3 | speed² < 1, fewer than 4 wheels on roads (surfaces 0..4) | `ResetTimeOutOfTrack` | 5.0 |

`stuckTime` goes back to 0 only when neither state 4 nor 1 holds and the speed is at least 1 m/s. It is **not** cleared when the state changes: 2 s off the road and then a touch of
the body reset the car at once. With all four wheels on the road and no speed the timer stands still.

| | Rally | Arcade, network | Replay |
|---|---|---|---|
| Place | the current reset point | 3 points back; wraps at the start of a lap in arcade, stops at the first point in a network rally | no reset |
| Ghost afterwards | no | at least 5000 ms, and until it touches no other car and no sign; not after the finish | |

There is **no time penalty**: the clock goes on. `PlaceAt` clears speed, controls, gearbox, wheels, stuck and wrong-way state and the particles. Damage, setup, race time and passed gates
stay.

## Wrong way

`EndFrame`, local car, not in a replay. The last four different reset points are kept. If each has a smaller number than the one before, `wrongWay` = 1 and text 0x118 "WRONG WAY !"
is shown at y = 300. No time or distance penalty. In a network race the car is a ghost as long as it lasts, and the surface sounds are not updated.

There is no "out of time" and no "off the track" rule besides the automatic reset.

## Damage messages and retirement

Once per frame, if `damageEnabled`. Limit: 0.9 novice, 0.8 intermediate, 0.7 expert; 0.8 in network games and time trials. Each part is reported once until it is repaired:

| Part | Body | Gearbox | Engine | Drive shaft | Brakes | Wheels | Steering | Car broke down |
|---|---|---|---|---|---|---|---|---|
| `messageId` | 1 | 7 | 2 | 3 | 5 | 4 | 6 | 8 |

Texts 0x172 to 0x179, shown for 5000 ms at y = 342.

The car **breaks down** when more than 3 of the 7 parts are over the limit, and only in a championship that is neither arcade nor network, with exactly one local player. Then the
throttle is off, and after 5000 ms "game over" (state 10) comes; the menu after it offers only restart and quit. In all other modes a wreck can go on.

## Ranking

- Stage: by stage time, then by name (`strcmp`). Rally: by the sum of stage times, then by name. Championship: by points, then by name.
- Position during an arcade race ("n/6"): splits passed, then number of the reset point, then distance to the next point.
- Position in a rally: worked out when the local player passes a split, among all players who have at least that many splits, by their times at it. It stays until the next split.

## What the screen shows

The code is in [race_mode.cpp](../../src/race_mode.cpp) and [car_render.cpp](../../src/car_render.cpp).

| Value | Formula |
|---|---|
| Race time | MM:SS:hh, hundredths cut off, 0 while the clock is negative |
| Distance to the finish | whole metres (rounded to nearest); miles: `int(d * 0.6213712)`; printed as `d / 1000 . d / 100 % 10`, cut off |
| Speed needle | `f = speed * 3.6 / overlaySpeedMax`, limited to 0..1 |
| Rpm needle | `f = GetSmoothedRpm() / overlayRpmMax` |
| Needle angle | `5/4 pi - 3/2 pi * f` radians |
| Smoothed rpm | r = engine speed; below `lim = 1.5 idle`: `(r / lim)² * (lim - idle) + idle` |
| Gear | column `engaged gear + 1` of 8 in the picture; the engaged gear is 0 (neutral) while the clutch is at 0.5 or less |
| Lap | `min(laps + 1, all laps)` |
| Split difference | shown 3000 ms. Rally: against the best other time at this split; time trial: against the record; arcade: against the fastest other car |
| Standings (rally, from the first standings on) | six lines. Line 1: the leader with his time. The others with the difference to him: places 2..6 if the player is 1st to 4th; else two before to two after the player; at the end of the list the last five |

Imperial units change the dial picture only; the needle uses km/h in both cases.

Alpha is stored in a byte: `255 - (race time >> 2)` for "wrong way", `255 - (age >> 2)` for the damage messages. Both wrap, so the text pulses with a period of 1024 ms.

Nothing of this is drawn in a replay, or after the result screens have started. Mirror and gauges are drawn during the countdown.

## After the finish

Screens are the overlay states of [main-loop.md](main-loop.md). Return or a left click goes on.

| Mode | Order |
|---|---|
| Rally | 3 summary, 4 stage results; after the last local player 5 total results; after the last stage of a championship rally 6 points |
| Arcade | 4 stage results, 5 total results; after the last stage of a championship rally 6 points |
| Time trial | 3 summary |
| Then | the replay with its bar (2); from there 11 save the replay, or 9 menu |
| End of a championship rally | after the replay 8 awards, or 10 game over if not qualified ([career.md](career.md)) |

`RaceSession::Run` ([race_session.cpp](../../src/race_session.cpp)), for each local player in turn:

1. Snapshot 0 of the car (setup and damage; [car_snapshot.cpp](../../src/car_snapshot.cpp)).
2. Race. The local player's own stage record is entered inside the race loop, when the result screens start. Then snapshot 1. After it the results of the other players of a network game are entered, and the time of the whole rally ([career.md](career.md)).
3. Snapshot 0 again (single stage and time trial: the car is repaired instead), then the replay in a loop; each new round starts from snapshot 0. Its "restart" does the same.
4. Rallies: snapshot 1 is restored, so damage is carried to the next stage. Single stage and time trial: the car is repaired before and after, and the stage can be driven
   again without loading.

Menu during the race (Esc): continue, options (four volumes, 0 to 100 in steps of 10), restart (not in network or relay races), quit. The race is paused, except in a network game.

## Ghost

Any new stage record outside arcade races saves the drive as `data/replay/replay<rally>_<stage>.ini` and `.rep`. A time trial with the ghost option loads it. The ghost starts with the clock and
never collides. It is drawn if it is more than 10 m and less than 1.5 times the view distance away, with alpha `(int(distance) - 10) * 0.02`, at most 1. Players that are ghosts
after a reset are drawn with alpha 0.25.

## Network

- Delay limits, clock correction and removal: [main-loop.md](main-loop.md). Messages: [network.md](../formats/network.md).
- Kick-out limits (host's option): off, 500, 1000, 1500, 2000, 2500, 3000 ms (`g_kickoutLimits`, [net_race.cpp](../../src/net_race.cpp)).
- Ghost mode (option): the other cars are always ghosts.
- After his own finish the player becomes a ghost and watches the others until all results are in. Recording stops then.
- A lost connection ends the race.

## Loose signs and posts

`StageSign::Step` in [stage_sign.cpp](../../src/stage_sign.cpp), every 4 ms step. A sign tests every car within `sqrt(1000)` = 31.6 m that is no ghost car. A hit wakes it. While awake it
gets the force `-14.715 * mass` (1.5 g) and drag, collides with the ground, and sleeps again when speed², turning speed² and their changes are below 0.001, or 30 s after the last hit.
A player that is a ghost after a reset does not move signs, but touching one counts as contact and keeps the car a ghost. All signs go back to their places at the start of a race and of a replay.
