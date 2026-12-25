# Physics of the car

Units: metres, seconds, kilograms, newtons; time counters in ms. Every formula here was read twice in the source. Order of additions: see
[determinism.md](determinism.md#order-of-sums).

## Conventions

- Row vectors: `world = v * M`. The rows of a matrix are right, up, forward, position. Left-handed, y up.
- Wheels 0, 1 are in front, 2, 3 behind. Two wheels of an axle are mirrored, which gives the `±` below.
- `dt` is 0.004 in a normal race.
- Constants come from the car file, the tyre files and the stage: [config-keys.md](../formats/config-keys.md).

| State | Where | Class |
|---|---|---|
| position, rotation (matrix and quaternion), `linMom`, `angMom`, `vel`, `angVel`, forces | [car_body.h](../../include/car_body.h) | `CarBody` |
| `compress`, spring speed, `load` | [car.h](../../include/car.h) | `CarSpring`, `spring[4]` |
| `spin`, `latSlipState`, `lonSlipState`, damage | [car.h](../../include/car.h) | `Wheel`, `wheel[4]` |
| `engineSpeed` (rpm), gear, clutch, shift state | [drivetrain.cpp](../../src/drivetrain.cpp) | `Drivetrain` |

## One step: `Car::PhysicsStep(dt)`

[car_physics.cpp](../../src/car_physics.cpp)

1. Gravity `-9.81 * mass`. If no wheel touches the ground, half of it is added again (1.5 g in the air).
2. Aerodynamics:

       h    = 0.625 * sum of the four groundClearance
       e    = exp(-3 * h^4)
       down = e * downForceConst * speed²              along -up, at downForceCenter
       drag = (dr² * aero.x + du² * aero.y + df² * aero.z) * (1 + 0.4 * damageBody) * speed²
                                                       against the velocity, at aeroDragLoc, if speed² > 1
   `dr, du, df`: direction of motion along right, up, forward.
3. Suspension forces. `Integrate`.
4. Brakes, then `SetThrottle`, `ComputeEngineTorque`, `DistributeDifferential`.
5. `UpdateForces` for each wheel. `Integrate`. `IntegrateRotation`.
6. Collision with the stage: `CollectNearbyGeometry`, `Collide`. With contact: `Respond`, back to the saved position and rotation, `IntegrateRotation` again, `Damp`; if the step before had no contact,
   position and centre also move by 0.05 of the way back. Without contact only `Damp`.
7. `UpdateWheelContact`. `IntegrateSpin` for each wheel. `Drivetrain::Update`.

`PlaceAt` puts the car on the ground: it lowers the car by at most 15 m with sphere casts and runs `PhysicsStep(0.01)` 100 times.

## Rigid body

[car_body.cpp](../../src/car_body.cpp)

    Integrate:          linMom += force * dt + force2        (force2, torque2 are impulses)
                        angMom += torque * dt + torque2
                        vel = linMom * invMass               angVel = angMom * inertia
    IntegrateRotation:  centre += vel * dt
                        q += 0.5 * dt * (0, angVel) * q      normalised only if its length is outside 0.9999 .. 1.0001
    Damp(a, b):         linMom -= linMom * a * dt            angMom -= angMom * b * dt

`inertia` is the inverse inertia in world axes: local axes, scaled by the inverse of the three moments, turned back.
The position of the model is the centre of mass minus the turned `offset`. `PointVel(p)` is `angVel x (p - centre)`, without `vel`.

## Suspension

`ApplySuspensionForces`, `UpdateWheelContact` in [car_physics.cpp](../../src/car_physics.cpp).

    f = (rest - compress) * springConst + (vel < 0 ? rebound : bump) * vel
    if compress < limit:  f += (limit - compress) * dampRate          (bump stop)
    f += roll bar        (k * difference of the two wheels of the axle, opposite signs)
    f = max(f, 0)        applied along the body's up axis at spring.anchor;  load = f

`compress` is the distance from the top of the travel: a small value is a compressed spring. A wheel in the air has `load = 0`.

Contact of a wheel: a sphere of radius `0.45 * tireWidth` is cast down from above the wheel. With the hit distance `dist`:

    active  = dist < suspMax + tireRadius
    x       = max(0, dist - tireRadius)
    vNew    = V - (spring force without roll bar + up.y * tireMass * 9.81) * dt * invTireMass
    pNew    = previous + vNew * dt

If the ground (`top - x`) is lower than `pNew`, the wheel leaves the ground and moves on its own; at the end of the travel it bounces with 0.7 of its speed. Otherwise it follows the ground, and
its speed is the change of position divided by `dt`, limited to 0..10 at the stop. The hit triangle gives the normal, the surface and the roughness.

Damage of a wheel: `springConst * (1 - 0.45 d)`, `bump` and `rebound` `* (1 - 0.96 d)` (`ApplyWheel`, [car_damage.cpp](../../src/car_damage.cpp)).

## Tyres

`Wheel::UpdateForces` in [wheel.cpp](../../src/wheel.cpp), for an active wheel with load above a minimum. `S` is the tyre on the current surface; `L = load * 0.001`.

**Axes and slip speeds**

    lon = normalize(axle x normal)     lat = normalize(normal x forward)     camber = ±sqrt(1 - (axle . lat)²)
    v = vel + PointVel(contact)        latVel = v . lat                      lonVel = v . lon

**Properties at this load**

    stiffLon    = L² * lonStiffnessSquare + L * lonStiffnessLinear
    stiffLat    = sin(2 * atan(L / latStiffnessLoad)) * latStiffnessMax
    stiffCamber = L² * camberStiffnessSquare + L * camberStiffnessLinear
    frictionLon = L * lonFrictionPerLoad + lonFriction       frictionLat likewise
    ratio       = frictionLon * stiffLat / (frictionLat * stiffLon)

**Slip with relaxation** (`lonRelaxRate = 10 / (pi * tireRadius)`, `latRelaxRate = 1 / (pi * tireRadius)`)

    blend = |lonVel| * dt * lonRelaxRate * 2
    blend >= 1:  slipRatio = (spin * r - lonVel) / |lonVel|;   lonSlipState = -slipRatio
    blend <  1:  lonSlipState *= -0.7 if lonVel changed its sign
                 lonSlipState += ((lonVel - spin * r) - |lonVel| * lonSlipState) * dt * lonRelaxRate,   limited to ±10
                 slipRatio = -lonSlipState
    latSlipState += (latVel - latSlipState * |lonVel|) * latRelaxRate * dt
    blend <  1:  latSlipState = (1 - blend) * latVel / (|lonVel| + 0.01) + blend * latSlipState
    alpha = atan(latSlipState)

**Curve** `Pacejka(x, B, C, D, E)`

    bx = B * x;   y = E * atan(bx) + (1 - E) * bx;   result = D * sin(C * atan(y))

**Forces**

    slipLonN = slipRatio * stiffLon / (load * frictionLon)
    slipLatN = latSlipState * stiffLat / (load * frictionLat)
    slipLat  = slipLatN / max(1 ∓ camber * stiffCamber / (load * frictionLat), 0.0001)      minus for alpha >= 0
    align    = Pacejka(slipLatN * pneumaticOffset, 0.852, 2.3, 0.51, -2.75) * load * pneumaticTrail * frictionLat     (negative for wheels 2, 3)
    comb     = sqrt(slipLat² + slipLonN²)
    m        = comb > 2 pi ? 1 : (ratio + 1) / 2 - (0.5 - ratio / 2) * cos(comb / 2)
    g        = Pacejka(comb, 0.714, 1.4, 1.0, -0.2)
    h        = max(0.001, sqrt((m * latSlipState)² + slipRatio²))
    lon0     = g * slipRatio / h
    lat0     = -sign(alpha) * sqrt(max(0, g² - lon0²))
    lonForce = load * frictionLon * lon0
    latForce = load * frictionLat * lat0 + align / tireRadius

**Near standstill** (`blend < 1`): if the slip speed can be stopped in one step (`|latVel / dt| < 9.81 * frictionLat`, the same for the other direction), the force is mixed with
the one that stops the slip exactly, from the effective mass at the contact. This keeps a parked car on a slope.

The force `lat * latForce + lon * lonForce` acts at the contact point. For the wheel's rotation:

    rollingResistance = load * S.rollingResistance
    torqueB.z = |sin(alpha) * latForce| * inducedDrag * sign(spin) + (0.981 * steerDamage + 0.00981) * spin * tireMass * tireRadius

`ffCentering` and `ffFriction` are only for the force feedback.

**Rotation**, `IntegrateSpin`:

    I = inertia + (driven wheel: reactionTorque * driveShare / 2)
    spin += (driveTorque * driveShare / 2 - (torqueB.z + lonForce) * r) / I * dt
    then toward 0, never past it, by (rollingResistance * r + extraTorque) / I * dt          (extraTorque = brake)

## Brakes

`SetupBrakes`, [car_physics.cpp](../../src/car_physics.cpp). Per wheel:

    front: brake * brakeTorque / 2 * brakeFrontShare       * (1 - 0.7 * brakeDamage)
    rear:  brake * brakeTorque / 2 * (1 - brakeFrontShare) * (1 - 0.7 * brakeDamage) + handbrake * handBrakeTorque / 2

## Engine and drivetrain

[drivetrain.cpp](../../src/drivetrain.cpp). Damage values run from 0 to 1. `R = ratio[gear] * endRatio`.

    TorqueAtRpm    = curve(rpm) * (1 - 0.2 * damageEngine) * torqueMax         curve: Catmull-Rom, straight in the first and last part
    drag           = -max(rpm, idle) * engineFriction
    engineTorque   = (TorqueAtRpm - drag) * throttleEff + drag
    drive torque   = R * engineTorque * clutch * (1 - 0.2 * damageDriveshaft)
    reactionTorque = endRatio² * inertiaDriveShaft + R² * gearInertia + (1 - 0.2 * damageDriveshaft) * clutch * inertiaEngine * R²

- **Differential**: before the tyre forces each wheel gets the share `(|spin| + bias) / (sum of both)`; with two driven wheels the share is doubled.
  After them the spins are limited: with `q = r / (2 - differentialLock)`, where `r` is twice the axle speed that fits the engine, no driven wheel is faster than `q` or slower than `(1 - differentialLock) * q`.
- **Engine speed**: with the clutch closed it follows the wheels. When slipping:
  `engineSpeed += (1 - clutch) * engineTorque * 9.549 * dt / I + (wheel rpm - engineSpeed) * clutch`; never negative.
- **Gear change**: state 1 opens the clutch in `clutchReleaseTime`, 2 waits `gearShiftTime * (1 + 2.25 * damageGearbox)`, 3 closes it in `clutchEngageTime`. The throttle follows the clutch.
- **Automatic**: `SelectGear` compares the engine speed that belongs to the car's speed with `shiftUp` and `shiftDown`. The top gear is lost at `damageGearbox >= 0.9`.
- Neutral has gear number 0 and uses the ratio and inertia of the first gear, but the clutch stays open.
- `driveType`: 1 rear, 2 front, 3 all wheels.

## Steering

`UpdateSteering`, [car_physics.cpp](../../src/car_physics.cpp).

    no key: steer *= pow(1 - tireCenteringSpeed, dt)
    key:    steer += key * dt * ((1 - peak) * steeringSpeeds[0] + peak * steeringSpeeds[1]),  limited to ±1
    damage d of the wheel: steer * (1 - 0.5 d) ∓ 0.25 d

An analog controller sets `steer` directly. The angle is `steer` times the lock of that side; the inner and outer wheel differ. Camber follows the spring travel, for a solid rear axle the
height difference of the wheels.

## Collision with the stage

[car_body.cpp](../../src/car_body.cpp), [col_model.cpp](../../src/col_model.cpp), [boxes_overlap.cpp](../../src/boxes_overlap.cpp). The triangles near the car are collected from a tree; the collision shape of the car is tested against them.

`Respond` works with velocities, not depths. For each contact at `p` with normal `n` and lever `r = p - centre`:

    v    = vel + PointVel(p);   used only if v . n < 0
    pen  = approach speed along n, weighted: every axis component is divided by the sum of that component over all contacts of the same sign (at least 0.001)
    imp  = pen / (n . ((inertia(r x n)) x r) + invMass)
    normal impulse   = n * imp * elasticity[surface]
    slide            = part of v along the surface,  direction t,  length s;   ignored below 0.001 m/s
    F                = imp / dt;   grip = bodyFriction[surface] * 9.81
    F                = F * (s / dt) / grip      if s / dt < grip
    friction force   = -t * F' * bodyFriction[surface]

`F'` is `F` scaled per axis and sign, so that the sum over all contacts is at most `mass * 9.81` on each axis. The weights mean that many contacts do not add up. A contact with an approach speed
above `damageSpeedMin` is kept for the damage. Sparks need a surface that allows them and more than 3 m/s of sliding. `Integrate` runs at the end.

## Collision between cars

`CollideWithCar`, `ApplyCarCollisions` in [car_collision.cpp](../../src/car_collision.cpp): triangles of one car against the other. `ResolveContacts` works like `Respond` with `2 * pen` and without elasticity and friction.
All pairs are tested first; the impulses are applied after that.

## Damage

`ProcessContacts` in [car_damage.cpp](../../src/car_damage.cpp), every 20 ms, for up to 256 stored contacts:

    k = clamp((strength - damageSpeedMin) / (damageSpeedMax - damageSpeedMin), 0, 1)
    inner radius = 0.2 k        outer radius = 0.7 k + 0.1

Vertices near the contact are pushed in. Mechanical parts take damage when the contact is within the outer radius of the part, in full inside the inner radius, falling smoothly to 0:

| Part | Amount per contact | Chance |
|---|---|---|
| body | 0.005 k | always |
| gearbox | 0.01 k | 64 / 256 |
| wheel (springs) | 0.02 k | always |
| steering | 0.03 k (radius x 1.5) | 40 / 128 |
| brake | 0.02 k (radius x 1.5) | 50 / 128 |
| engine | 0.03 k | 35 / 128 |
| drive shaft | 0.03 k | 64 / 128 |

Braking with more than half force while a contact is processed wears the brake by `0.0002 * brake`. The windows break above strength 10, on the side given by the
normal; above 35 all four break. The hood (front) or trunk (rear) comes loose above 15; above 25 `rand()` picks one of the two.
Nothing happens if damage is switched off, or after the finish of the race.
