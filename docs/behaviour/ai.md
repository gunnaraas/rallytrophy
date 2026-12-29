# Computer drivers

[ai_driver.cpp](../../src/ai_driver.cpp), [ai_obstacles.cpp](../../src/ai_obstacles.cpp), [ai_path.cpp](../../src/ai_path.cpp), [ai_segment.cpp](../../src/ai_segment.cpp).

A driver gives steering, throttle and brake, like a player. The car has the same physics; gears are always automatic. There is **no rubber banding**: no code changes a driver with the
distance to the player or the position in the race.

## Who has a driver

- `Player::CreateCar` ([player.cpp](../../src/player.cpp)) makes an `AIDriver` only in an arcade race that is not a network game, for the opponents and also for the human.
- Only `SingleRace` ([single_race.cpp](../../src/single_race.cpp)) calls it, in **every simulation step** (4 ms, the last one of a frame may be shorter), just before `Car::Update`, unless the race is held.
  It also runs during the countdown.
- For the human only the first steps run (segment, heading, position on the path). Nothing outside the driver reads the result: "wrong way" comes from the reset points
  ([car_physics.cpp](../../src/car_physics.cpp)), not from the path. The only effect is one `rand()` draw for the start offset.
- Championship opponents never drive; their times are computed (`Player::SimulateStageTimes`).
- Opponents: cars and names from two tables in [game.cpp](../../src/game.cpp), chosen by the difficulty. Car models (`g_opponentCarModels`): novice 1, 3, 7, 5, 1; intermediate 3, 9, 15, 17, 13; expert 21, 19, 17, 11, 13.

## The path

A closed chain of nodes. File layout: [stage-data.md](../formats/stage-data.md).

- Node: position, `halfWidth` of the road, sideways offset of the racing line (positive = right).
- Segment: from node i to i + 1, the last one back to node 0; two control points `c0`, `c1`, two control offsets, `curve`, `brakingAllowed`.

The middle of the road is a Catmull-Rom spline through node, control point, control point, node, and so on. Each segment has three pieces, a-c0, c0-c1, c1-b. For a piece from `p1` to `p2`,
with `p0` before and `p3` after it ([spline.cpp](../../src/spline.cpp)):

    p(t) = (1.5 p1 - 0.5 p0 - 1.5 p2 + 0.5 p3) t^3 + (p0 - 2.5 p1 + 2 p2 - 0.5 p3) t^2 + (0.5 p2 - 0.5 p0) t + p1

The same spline over the offsets gives the racing line. The half width is **linear** between the nodes:

    halfWidth  = (1 - segmentPos) * a.halfWidth + segmentPos * b.halfWidth
    segmentPos = length driven along the three straight chords / their total length

## Order of one step

`AIDriver::Update`:

1. clear the values of the step (`ClearTick`, among them `overtakeFactor`); find the segment; heading = forward axis of the body without y, normalised;
2. wander; start phase;
3. steering: position on the path, look-ahead point, steering value;
4. obstacles;
5. wheel slip; predicted point; pedals;
6. write steering and pedals into the car; stuck test.

The steering is computed before the obstacles, so it uses the `avoidSteer` of the **previous step**.

### Find the segment

At first, or after a reset, all segments (distance below 10000). Later the current one and the next four, then the previous one if it is nearer. The distance is the smallest 3D distance to the three straight chords.

### Position on the path (`UpdatePathTarget`)

- The nearest chord (horizontal distance) chooses the piece; `t` = horizontal distance along it / its length in 3D.
- `pathPoint` = p(t). The direction `d` goes from there to p(t + 1.25 / length); `length` is horizontal here. `d` is normalised for the edges. Past the end of the piece the next piece is used with `t' = (t2 - 1) * length * (1.25 / next length)`;
  the second 1.25 is an error of the original.
- Edges: `pathPoint ± halfWidth * (d.z, 0, -d.x)`, plus = right. The edge distances are horizontal, car to edge point.
- The car is off the track if one of them is larger than twice the half width. Only the driver itself stores this.
- Start offset, drawn once: `(rand() % 3000) / 3000 + 2`, so 2 to 3 m, to the side of the nearer edge (negative = left).

### Look-ahead point (`UpdateLookAheadTarget`)

    distance = clamp(1.43 * (velocity . forward) + 1, 5, 36)      metres

- Counted from the **start of the current piece**, not from the car, over the pieces that follow; in the last one `t = 1 - (sum - distance) / length`.
- **Original error**: the four control points taken are those of the piece *after* the one found. The point is one piece further than computed.
- Target = path point + right * m. Normally m is the racing line offset. In the start phase, with `b = race time / 10000`: `m = (1 - b) * startOffset + b * offset`.
  The race time starts at -3000 ms, so b is negative during the countdown. The phase ends when the time is above 10000 ms.

### Steering

    n           = normalise(target.z - car.z, 0, -(target.x - car.x))
    steerOffset = n . heading                                   minus the sine of the angle to the target, target right = negative
    steer       = (skill[2] + oversteering) * (avoidSteer - steerOffset) * steerWander
    axis        = clamp(steer / ((lockIn + lockOut) / 2), -1, 1)          positive = right

The value goes straight into the car as an analog value, without a ramp.

### Wheel slip (`UpdateTractionLimits`)

Over the driven wheels with ground contact, `s` = longitudinal slip ratio:

    wheelSpin = clamp(max(s) - 0.2, 0, 1)
    wheelLock = -(min(s) + 0.2)   if -1 <= min(s) < -0.2, else 0

Without such a wheel `wheelSpin` is 0 and `wheelLock` keeps its old value.

### Predicted point (`UpdatePredictedTarget`)

`car position + horizontal velocity * 1.43 s`, the speed counted up to 15 m/s. From the current segment the code walks forward while the next segment is nearer. Then the same
calculation as for the position on the path gives `pathPoint` and `halfWidth` there. The point has y = 0, but the distance to the segments is 3D: on high ground the height disturbs the choice.

### Pedals (`UpdatePedals`)

`toPoint` = path point at the predicted place minus the car position; `v` = horizontal velocity.

    limit     = skill[1] + slowDownStart
    overshoot = max(limit, |toPoint - v| - halfWidth + skill[0])               horizontal length

If `brakingAllowed` of the current segment is not 0 **and** the speed is above 5 m/s:

    throttle = 1.2 / ((overshoot - limit) * slowDownHardness + 1) * throttleWander
    x        = max(int(overshoot), int(brakingStart))
    brake    = x < brakingEnd ? (x - brakingStart) / (4 / brakingHardness) : 0

Otherwise throttle 1, brake 0. Then, in this order:

1. `throttle *= 1 - wheelSpin`; if the result is 0 and `wheelSpin` is 1: 0.1.
2. If `wheelLock > 0`: `brake /= 1 + wheelLock`, `throttle += 0.5 * wheelLock`. So locked wheels **raise** the throttle.
3. If `overtakeFactor > 0`: `throttle /= overtakeFactor` (below).
4. If the look-ahead segment is not the current one, its `|curve| > 70` and the horizontal speed is above 10 m/s: throttle 0, brake 1.
5. Novice: throttle at most 0.8.
6. If the throttle is below 0.5 and the horizontal speed below 5 m/s: throttle 0.5, brake 0.
7. Both at most 1.

With the values 4 and 6 the formula brakes with 0.25 at most, only for an overshoot from 5 to 6 m, and not at all above that. In the shipped stages rule 4 can apply only to three segments: one in track 4 stage 7, two in track 5 stage 8.

### Gears

The driver does not choose them. `Car::Update` calls `ShiftTo(SelectGear())` for computer cars in every step, without the 1.4 s pause of the player's automatic gearbox, and never into reverse.
`SelectGear` ([drivetrain.cpp](../../src/drivetrain.cpp)): `w = speed * 60 / (2 pi * tyre radius)`, backward speed taken out;

- down, while gear > 1: if `ratio[g+1] * endRatio * w <= shiftDown[g+1]`, unless `ratio[g] * endRatio * w > shiftUp[g]`;
- up, while gear < number of gears: if the engine speed `>= shiftUp[g+1]`, unless the speed in the next gear would be below `shiftDown[g+2]`.

The handbrake is never used.

## Start

There is no separate start behaviour: the driver already gives its normal pedals during the countdown, while the frozen car keeps its brake fully on (`skipInput`). Below 5 m/s that means at least half throttle.
For the first 10 s the target moves from the start offset to the racing line, as above.

## Stuck (`UpdateStuckState`)

Times in ms. After a reset nothing is tested for 1000 ms. The first line that fits:

| Condition | State | Timer |
|---|---|---|
| at least one wheel touches a surface whose entry in the stage's `reset` table is not 0 | 4 | runs, at any speed |
| no wheel has contact and the body does not touch the stage | 1 | runs, at any speed |
| speed < 1 m/s, body touches the stage | 2 | runs |
| speed < 1 m/s, fewer than four wheels on a surface with number < 5 | 3 | runs |
| speed < 1 m/s, otherwise | unchanged | stands |
| speed >= 1 m/s | 0 | 0 |

The car is put back when the timer passes `ResetTimeAir` (state 1), `ResetTimeJam` (2) or `ResetTimeOutOfTrack` (3) of `game.ini`; shipped values 5, 1 and 5 s. State 4 never leads to a reset, because the code compares with 4000.
The timer is one for all states and is not cleared by the reset; only a speed of 1 m/s or more clears it.

`SingleRace::RespawnPlayer`: nothing for a finished car. Otherwise the car becomes a ghost for a time and is placed at the third reset point before its present one, going back over the start line if needed.
The human's test is another function, in [car_checkpoints.cpp](../../src/car_checkpoints.cpp).

## Differences between drivers

### Tuning

| Value | Default in the code | Key in `data/extras/ai_<model>.ini` |
|---|---|---|
| brakingEnd | 6 | `BrakingEnd` |
| brakingHardness | 1 | `BrakingHardness` |
| brakingStart | 4 | `BrakingStart` |
| oversteering | 0.8 | `OversteeringStrength` |
| slowDownHardness | 8 | `SlowDownHardness` |
| slowDownStart | 3 | `SlowDownStart` |

The file values are **added** to the defaults. The files are in `data/extras.bzf` of the 1.01 patch; a missing file is an error. Shipped, all `Braking...` keys are 0; the others:

| Model | Oversteering | Hardness | Start | Model | Oversteering | Hardness | Start |
|---|---|---|---|---|---|---|---|
| 1 | -0.4 | +3 | +1.5 | 15, 17 | -0.6 | 0 | 0 |
| 5, 7 | -0.4 | 0 | 0 | 19 | -0.5 | 0 | 0 |
| 8 | +1 | +2 | -0.5 | 20 | +0.6 | -1 | +0.5 |
| 9 | -0.65 | +2 | -0.5 | 21 | -0.65 | 0 | 0 |
| 11, 13 | -0.3 | 0 | 0 | 22 | +1 | +1 | -0.75 |

All other models: 0. Constants of the code only: path step 1.25 m, look-ahead 1.43 s, prediction speed 15 m/s, novice throttle cut 0.2.

### Skill

`skill[0..2]` comes from a table by the number of the rally only, not by the difficulty: 1, 0, 1; for rally 4 (index 3): 1.5, 1, 1.5. The three are added in the formulas above.

### Difficulty

| | Novice | Intermediate | Expert |
|---|---|---|---|
| wander range | ±90 % | ±25 % | ±15 % |
| largest throttle | 0.8 | 1 | 1 |
| limit of `avoidSteer` | 0.43 | 0.31 | 0.28 |
| cars and names | own table each | | |

### Wander

`steerWander` and `throttleWander` start at 1 and move by 0.0001 per step toward a target `(rand() % (2n) - n) / 100 + 1`, n = 90, 25, 15; steering is drawn first. A new target is drawn only when the value is
**exactly equal** to the old one. In a calculation in `f32` (36 runs of 60 000 steps, 4 minutes each) the value hit its target once; otherwise it stayed beside it. So in effect each driver has one random value per race.

### State at the start of a race

`Reset`, called by `SingleRace::PlaceAtStart`: both wanders 1, start offset not drawn (-1000), start phase on, no segment, the list of the other cars (all players, also the human), then the skill.
`avoidSteer` is not cleared, but it is computed again in every step.

## Other cars

`CheckObstacles`, not at a horizontal speed of 0. `avoidSteer` is 0 if nothing below sets it.

1. **Which cars count**: ahead (offset . heading > 0), nearer than 30 m, own forward speed higher than the other's. (A range of 40 m "when already avoiding" is in the code but never active.)
2. **Blocking**: the eight corners of the other car's box, measured sideways to the own velocity. It blocks unless all are more than 1.2 m to one side. No blocking car: end.
   The farthest blocking car is treated first; cars that do not block are marked left or right of the path direction.
3. **Pass left**: add up `1 - cos(angle)` between the present direction and the line from the own front right lower corner to the leftmost corner of the obstacle. Turn the direction by the sum, look for the next
   car that blocks it, repeat. **Pass right** the same with the front left corner and the rightmost corner. `1 - cos` is used as if it were an angle.
4. For each side: `V` = cosine between the last direction and the velocity, `A` = cosine between it and the direction to the look-ahead point.

       if V2 + A2 < A1 + V1:   avoidSteer =  A2, 0 if negative
       else:                   avoidSteer = -A1, 0 if positive                  1 = left loop, 2 = right loop

   The setting to 0 is left out if the obstacle is the human and the own speed is at least 5 m/s.
5. **Limit** (table above). Beyond it `avoidSteer` becomes +0.1 or -0.1, except when the obstacle is the human and `CanOvertake` is true: then it stays as it is, up to 1.
6. Below 1 m/s: 0.

There is no test whether the road is wide enough.

`CanOvertake`:

    result = own^2 * 2.5 > other^2   or   (other is the human and distance < 12 m and own^2 * 1.5 > other^2)          squared speeds
    ratio  = own speed / other speed                                                                                   not squared
    if ratio >= 1 and (speed > 5, or > 2 in the start phase, or other is the human):
        overtakeFactor = (ratio * max(1, 15 - distance) + 1) * 2            * 1.25 if result

The factor is at least 4 and **divides the throttle**: a driver that has to swerve close behind a car lifts almost completely.

### The broken rotation

In step 3 the turned direction is not a rotation. `operator*(Vec3, SceneTransform)` ([scene_transform.cpp](../../src/scene_transform.cpp)) reads the matrix from the stack, at the address of its own argument.
The words found there, read in the disassembly of `RallyTrophy.exe` (calls at 0x4a07c4 and 0x4a0a5a), give:

    direction.x = best                         the largest distance found so far, metres
    direction.y = 0
    direction.z = toPathPoint.z * best2 + e

`best2` is the distance of the car chosen in the last pass of either loop (1000 if none, 0 after the human) and is not set in the very first pass. `e` is a leftover, normally 0 (inferred). The other words are a pointer and a
zero, so practically 0. The direction therefore points to world +x or ±z and has nothing to do with the obstacle.

The intended rotation was `FromAxisAngle(up, -leftSum)` and `(up, +rightSum)`. The formula was not run and compared with the game. See also [quirks.md](quirks.md#computer-drivers).
