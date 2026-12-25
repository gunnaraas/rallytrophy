# Computer drivers

[ai_driver.cpp](../../src/ai_driver.cpp), [ai_obstacles.cpp](../../src/ai_obstacles.cpp), [ai_path.cpp](../../src/ai_path.cpp), [ai_segment.cpp](../../src/ai_segment.cpp).

A driver gives steering, throttle and brake, like a player. The car has the same physics; gears are always automatic. `AIDriver::Update` runs in **every 4 ms step**. For the local player only the
path position is computed; it is used for wrong-way and off-track tests.

## The path

A closed chain of nodes. File layout: [stage-data.md](../formats/stage-data.md).

- Node: position, width, sideways offset of the racing line.
- Segment: from node i to i + 1, the last one back to node 0; two control points, two control offsets, `curve`, `brakingAllowed`.

The middle of the road is a Catmull-Rom spline through node, control point, control point, node, and so on. The same spline over the offsets gives the racing line, over the widths the road's half width.

## One step

1. **Find the segment** nearest to the car: at first in the whole path, later only the previous, the current and the next four.
2. **Position on the path** (`UpdatePathTarget`): the point beside the car, the direction to a second point 1.25 m ahead, the distances to both edges. The car counts as off the track beyond twice the half width.
3. **Look-ahead point** (`UpdateLookAheadTarget`): `max(5, 1.43 * forward speed + 1)` metres ahead on the racing line, in some cases at most 36 m.
4. **Steering** (`ProportionalSteer`):

       steerOffset = perpendicular(direction to the target) . forward
       steer = (skill[2] + oversteeringStrength) * (avoidSteer - steerOffset) * steerWander
       axis  = clamp(steer / ((lockLeft + lockRight) / 2), -1, 1)

5. **Obstacles** (`CheckObstacles`), below, sets `avoidSteer`.
6. **Speed** (`UpdatePredictedTarget`, `UpdatePedals`): the driver looks where the car will be in 1.43 s (speed counted up to 15 m/s) and how far that is from the path:

       limit     = skill[1] + slowDownStart
       overshoot = max(limit, |path point - vel| - half width there + skill[0])               horizontal distance
       throttle  = 1.2 / ((overshoot - limit) * slowDownHardness + 1) * throttleWander
       v         = max(int(overshoot), brakingStart)
       brake     = v < brakingEnd ? (v - brakingStart) / (4 / brakingHardness) : 0
   Only above 5 m/s and where the segment allows braking (`brakingAllowed` not 0); elsewhere full throttle. (`path point` is stored relative to the car, so subtracting the velocity gives the distance after one second.)
   With the defaults 4 and 6 this formula brakes with 0.25 at most, and not at all for a large overshoot.
   A segment ahead with `|curve| > 70` at more than 10 m/s gives full brake. Below 5 m/s the throttle is at least 0.5. Novice drivers get at most 0.8.
   Spinning or locked wheels reduce throttle and brake.
7. **Stuck** (`UpdateStuck`): in the air, jammed, or off the track for longer than the times in `game.ini` puts the car back on the path. After that 1000 ms pause.

**Start**: for the first 10 s the target moves from a random sideways place, 2 to 3 m from the middle, to the racing line.

## Differences between drivers

- `ai_<model>.ini` changes the defaults for each car: braking end 6, hardness 1, start 4, oversteering 0.8, slow-down hardness 8, start 3.
- `skill[0..2]` comes from the difficulty and is multiplied per rally: 1, 0, 1; for rally number 3: 1.5, 1, 1.5.
- `steerWander` and `throttleWander` move by 0.0001 per step toward a random target around 1: within 90 % for novice, 25 % intermediate, 15 % expert. A new target is drawn only when the value is **exactly equal** to the old one.
  In a calculation of 400 000 steps (27 minutes) for each level, the value practically never hit the first real target; it stayed beside it. So in effect each driver has one random
  value per race. Keep the exact comparison to keep that.

## Other cars

Up to five opponents. One counts if it is ahead, slower, within 30 m (40 m when already avoiding), and its corners reach a band of 1.2 m around the own course. The driver compares the
angles needed to pass left and right, and takes a side if the road is wide enough. `avoidSteer` is limited to 0.28 (novice 0.43, intermediate 0.31), and is ±0.1 if it cannot overtake. Below 1 m/s it is 0.

One rotation in this code is broken in the original; see [quirks.md](quirks.md#computer-drivers). A port must choose what to do there and will not get the same avoidance.
