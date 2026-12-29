# Physics of the car

Units: metres, seconds, kilograms, newtons, radians; time counters in ms. Order of additions: see
[determinism.md](determinism.md#order-of-sums).

## Conventions

- Row vectors: `world = v * M`. The rows of a matrix are right (+x), up (+y), forward (+z), position. Left-handed.
- Wheels: **0 front left, 1 front right, 2 rear right, 3 rear left** (`tire_fl`, `tire_fr`, `tire_rr`, `tire_rl` in the model). Left is negative x.
- `a x b` is the usual formula `(ay bz - az by, ...)`.
- **Turning quantities have the opposite sign** of the textbook rule, everywhere in the program:

      torque       = force x (p - centre)
      SpinVelocityAt(p)  = (p - centre) x angVel
      quaternion   : see Rigid body

- `dt` is 0.004 in a normal race ([main-loop.md](main-loop.md)).
- Constants come from the car file, the tyre files and the stage: [config-keys.md](../formats/config-keys.md). `[setup]` marks a value with five steps, below.

| State | Where | Class |
|---|---|---|
| position, rotation (matrix and quaternion), `linMom`, `angMom`, `vel`, `angVel`, forces | [car_body.h](../../include/car_body.h) | `CarBody` |
| `length`, spring speed, `load` | [car.h](../../include/car.h) | `CarSpring`, `spring[4]`; `load` also in `Wheel` |
| `spin` (rad/s), `latSlipState`, `lonSlipState`, damage | [wheel.h](../../include/wheel.h) | `Wheel`, `wheel[4]` |
| `engineSpeed` (rpm), gear, clutch, shift state | [drivetrain.cpp](../../src/drivetrain.cpp) | `Drivetrain` |

## One step: `Car::PhysicsStep(dt)`

[car_physics.cpp](../../src/car_physics.cpp)

1. Position, matrix and quaternion are saved. Gravity `-9.81 * mass`. If no wheel had contact in the step before, half of it is added again (1.5 g in the air).
2. Aerodynamics:

       h    = 0.625 * sum of the four groundClearance
       e    = exp(-3 * h^4)
       down = e * downForceConst * speed²              along -up, at downForceCenter
       drag = (dr² * aero.x + du² * aero.y + df² * aero.z) * (1 + 0.4 * damageBody) * speed²
                                                       against the velocity, at aeroDragLoc, only if speed² > 1
   `dr, du, df`: direction of motion along right, up, forward. `groundClearance`: distance of the ground below the bottom of the body's box at the wheel, at least 0.
3. Suspension forces. `Integrate`.
4. Brakes, then `SetThrottle`, `ComputeEngineTorque`, `DistributeDifferential`.
5. `UpdateForces` for each wheel. `Integrate`. `IntegrateRotation`.
6. Collision with the stage: `CollectNearbyGeometry`, `Collide`. With contact: `Respond`, back to the saved position and rotation, `IntegrateRotation` again with the new velocities, `Damp`; if the step
   before had no contact, position and centre also move by 0.05 of the way back (saved position minus the position that touched). Without contact only `Damp`.
7. `UpdateWheelContact`. `IntegrateSpin` for each wheel. `Drivetrain::Update`.

`Car::Update` calls `UpdateSteering` after this, so the wheel angles used are those of the step before.

### Placing the car

`PlaceAt(point, matrix)` for the start and every reset:

1. Speeds, controls, gearbox, wheels, particles and counters are cleared. The car stands 1 m above the point along the up axis of the matrix.
2. If the matrix is not turned (its three diagonal elements are at least 0.999): spheres of the tyre radius are cast 15 m down at the four wheels. If a front and a rear wheel find ground,
   the car is lowered and pitched to the slope.
3. The same casts again; the car is lowered along its up axis until the nearest wheel has the travel of a standing car (`static`, below). Without ground it goes down by 15 m minus that travel.
4. `PhysicsStep(0.01)` 100 times. Then all momentum, the wheels and the gearbox are cleared again. The engine starts at `IdleRpm`, gear 0.

## Rigid body

[car_body.cpp](../../src/car_body.cpp)

    Integrate:          linMom += force * dt + force2        (force2, torque2 are impulses)
                        angMom += torque * dt + torque2
                        force = torque = force2 = torque2 = 0
                        vel = linMom / mass                  angVel = angMom * inertia
    IntegrateRotation:  centre = position + offset * matrix + vel * dt
                        q.x += dt/2 * (wx qw + wz qy - wy qz)            w = angVel
                        q.y += dt/2 * (wy qw + wx qz - wz qx)
                        q.z += dt/2 * (wz qw + wy qx - wx qy)
                        q.w -= dt/2 * (wx qx + wy qy + wz qz)
                        q normalised only if its squared length is outside 0.9999 .. 1.0001
                        new matrix, position = centre - offset * matrix, new inertia, angVel
    Damp(a, b):         linMom -= linMom * a * dt            angMom -= angMom * b * dt       (Damping in car.ini: 0.01, 0.05)

The matrix of a quaternion ([quat.cpp](../../src/quat.cpp)), rows right, up, forward:

    1 - 2(yy + zz)    2(xy - zw)        2(xz + yw)
    2(xy + zw)        1 - 2(xx + zz)    2(yz - xw)
    2(xz - yw)        2(yz + xw)        1 - 2(xx + yy)

`inertia` is the inverse of the three moments, `MomentOfInertia * Mass`, and it does **not** turn with the car. `CarBody::UpdateInertia` scales the rows of the rotation matrix R by the inverse moments
and multiplies by R transposed on the right: `D * R * transpose(R) = D`. The right order would be `transpose(R) * D * R`. So `inertia` is always `diag(1 / Ix, 1 / Iy, 1 / Iz)`, and the moments belong
to the axes of the **world**: a car that points along world x pitches with the moment meant for roll, and rolls with the one for pitch. The y moment is right as long as the car stands level.
`offset` is `CenterOfMass` (`CarBody::centerOfMass`). `SpinVelocityAt` does not contain `vel`.

## Suspension

`ApplySuspensionForces`, `UpdateWheelContact` in [car_physics.cpp](../../src/car_physics.cpp).

    f = (rest - length) * springConst + (vel < 0 ? rebound : bump) * vel          vel > 0: the wheel moves up
    if length < limit:  f += (limit - length) * bumperConst          (rubber stop: BumperLength, BumperConst)
    f += roll bar         front left  + k (length1 - length0),  front right the negative
                          rear left   + k (length2 - length3),  rear right the negative
    f = max(f, 0)         applied along the body's up axis at spring.anchor;  load = f

`length` is the distance from the top of the travel: a small value is a compressed spring. The anchor is the place of the wheel in the model. A wheel in the air has `load = 0`.
The travel of a standing car, used for camber and placing, is `static = rest - (mass * 9.81 / 4) / springConst`.

Contact of a wheel: a sphere of radius `0.45 * tireWidth` is cast down along the body's up axis from above the wheel. With the hit distance `dist` (from the wheel's top position, counted for the bottom of the sphere):

    active  = dist < suspMax + tireRadius
    x       = active ? max(0, dist - tireRadius) : suspMax
    s       = spring force without roll bar, not limited to 0
    vNew    = V - (s + up.y * tireMass * 9.81) * dt / tireMass
    pNew    = previous height + vNew * dt
    ground  = top - x;   stop = top - suspMin

| Case | Height of the wheel | Spring speed | Contact |
|---|---|---|---|
| ground < pNew, pNew <= stop | pNew | vNew | no |
| ground < pNew, pNew > stop | stop | -0.7 * abs(vNew) | no |
| else, ground <= stop | ground | (ground - previous) / dt | if active |
| else | stop | the same, limited to 0..10 | if active |

If the cast found nothing the speed is 0 in the last two rows. `length = top - height`. The hit triangle gives the normal, the surface and the roughness; if none is found within the sphere plus 0.01 m the wheel has no contact.

## Tyres

`Wheel::UpdateForces` in [wheel.cpp](../../src/wheel.cpp), for an active wheel with a load above 0.01 N. `S` is the tyre on the current surface; `L = load * 0.001` (kN).

`S` = values of the block `Dyn<NN>` in `tire<N>dynamics.ini` times the block `Tire<N>` of the car's `tires.ini`, N = the chosen tyre, NN = `Dynamics` of the surface in the stage file:

| Key | Members used below |
|---|---|
| `ZStiffness` | lonStiffnessSquare, lonStiffnessLinear, (third not used) |
| `XStiffness` | latStiffnessMax, latStiffnessLoad (kN), (third not used) |
| `CStiffness` | camberStiffnessSquare, camberStiffnessLinear |
| `ZFriction`, `XFriction` | lonFriction, lonFrictionPerLoad; latFriction, latFrictionPerLoad |

**Axes and slip speeds**

    lon = normalize(axle x normal)     lat = normalize(normal x forward)
    c      = min(1, |axle . lat|)      camber = sqrt(1 - c²), negative if axle . normal > 0
    v = vel + SpinVelocityAt(contact)        latVel = v . lat                      lonVel = v . lon

`axle` and `forward` are the wheel's right and forward axes in the world. If a cross product is shorter than 0.01, `lon` is the wheel's forward axis and `lat` its **up** axis. The contact point is the centre of the wheel, not the ground.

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

With a tyre radius of 0.25 m and 4 ms, `blend` is 1 at 9.8 m/s.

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
    lat0     = -sign(alpha) * sqrt(max(0, g² - lon0²))                                      sign(0) = 1
    lonForce = load * frictionLon * lon0
    latForce = load * frictionLat * lat0 + align / tireRadius

**Wheel torque**, from the forces so far:

    torqueB.z = |sin(alpha) * latForce| * inducedDrag * sign(spin)

**Near standstill** (`blend < 1`): if the slip speed can be stopped in one step, the force is mixed with the one that stops it. This keeps a parked car on a slope.

    ls    = spin * r - lonVel
    len   = |latVel * lat + ls * lon|;   dir = that vector / len;   a = contact - centre
    k     = load * len / (mass * 9.81 * (1 / mass + ((a x dir) * inertia x a) . dir))
    if |latVel / dt| < 9.81 * frictionLat:   latForce = blend * latForce - (1 - blend) * (dir . lat) * k / dt
    if |ls / dt|     < 9.81 * frictionLon:   w = |ls / dt| / (9.81 * frictionLon)
                                             lonForce = w * lonForce + (1 - w) * (dir . lon) * k / dt

The force `lat * latForce + lon * lonForce` acts at the contact point. At the end, also for a wheel without contact (its other values are 0 then):

    rollingResistance = load * S.rollingResistance
    torqueB.z += (0.981 * steerDamage + 0.00981) * spin * tireMass * tireRadius

For the force feedback only ([platform.md](platform.md#force-feedback)), with `ForceRange` {x, y} and `Roughness` of the surface:

    t           = x * pi / 2
    u           = |alpha| < t ? 0 : |latVel| * (|alpha| - t) / (pi / 2 - t) / y
    ffCentering = (1 - u²) * load / FFCenteringNominalLoad * frictionLat
    ffFriction  = roughness * load / FFFrictionNominalLoad * frictionLon

**Rotation**, `IntegrateSpin`:

    I = inertia + (driven wheel: inertiaAtWheels * driveShare / 2)
    spin += (driveTorque * driveShare / 2 - (torqueB.z + lonForce) * r) / I * dt
    then toward 0, never past it, by (rollingResistance * r + brakingTorque) / I * dt

## Brakes

`SetupBrakes`, [car_physics.cpp](../../src/car_physics.cpp). Per wheel:

    front: brake * brakeTorque / 2 * brakeFrontShare       * (1 - 0.7 * brakeDamage)
    rear:  brake * brakeTorque / 2 * (1 - brakeFrontShare) * (1 - 0.7 * brakeDamage) + handbrake * handBrakeTorque / 2

`brake` and `handbrake` are 0 to 1. How keys become these values: [platform.md](platform.md#driving-controls).

## Engine and drivetrain

[drivetrain.cpp](../../src/drivetrain.cpp). Damage values run from 0 to 1. `R = ratio[gear] * endRatio`.

    TorqueAtRpm(n) = curve(n) * (1 - 0.2 * damageEngine) * torqueMax
    n              = max(rpm, idle)
    drag           = -n * engineFriction
    engineTorque   = (TorqueAtRpm(n) - drag) * throttleEff + drag
    drive torque   = R * engineTorque * clutch * (1 - 0.2 * damageDriveshaft)
    inertiaAtWheels = endRatio² * inertiaDriveShaft + R² * gearInertia + (1 - 0.2 * damageDriveshaft) * clutch * inertiaEngine * R²

- **Curve**: Catmull-Rom between the points; straight in the last part and beyond it. In the first part `t0 + (t1 - t0) * n / n1`: straight, as if the first point stood at 0 rpm.
- **Driven wheels**: `driveType` is a bit mask, 1 rear, 2 front, 3 both. Shipped cars drive either the front or the rear axle.
- **Differential**: before the tyre forces each wheel gets the share `(|spin| + bias) / (sum of both)` within its axle; with two driven wheels the share is doubled.
- **After the tyre forces** (`Update`): `s` = mean spin of the driven wheels, set to 0 if it runs against the gear while the clutch is above 0.5. The engine speed is computed from it:

      wheelRpm = s * 9.549 * R
      clutch = 1:   engineSpeed = wheelRpm
      clutch < 1:   I = inertiaEngine                                                             if clutch < 0.001
                    I = inertiaEngine + clutch * (endRatio² * inertiaDriveShaft + R² * gearInertia + 2 * wheel inertia) / R²
                    engineSpeed += (1 - clutch) * engineTorque * 9.549 * dt / I + (wheelRpm - engineSpeed) * clutch
      never negative

  The second term has no `dt`: it acts per step.
- **Limited slip**: `s' = s`, or `engineSpeed / R * 0.10472` in a gear while the clutch is below 1; again 0 if it runs against the gear while the clutch is above 0.5. With `q = 2 s' / (2 - differentialLock)`,
  the size of the spin of every driven wheel is brought between `(1 - differentialLock) * |q|` and `|q|`; a wheel outside takes the limit with the sign of `q`.
  Lock 0 = both wheels turn alike, 1 = open.
- **The engine cannot stall.** Without throttle its speed can fall to 0; the torque is then that of the idle speed. Dial and sound use `GetSmoothedRpm`, which stays at or above idle ([race-rules.md](race-rules.md#what-the-screen-shows)).
- Neutral has gear number 0 and uses the ratio and inertia of the first gear, but the clutch stays open. Reverse is gear -1.

**Gear change**

| State | What happens | Ends after |
|---|---|---|
| 1 | clutch goes from 1 to 0 | clutchReleaseTime |
| 2 | clutch 0; at the end the new gear is in | gearShiftTime * (1 + 2.25 * damageGearbox) |
| 3 | clutch goes from 0 to 1 | clutchEngageTime |

The throttle is multiplied by the clutch meanwhile. A new request in state 1 or 2 changes the target; in state 3 it goes back to state 1 at the same clutch position. The top gear cannot be chosen at `damageGearbox >= 0.9`.

**Automatic**: `SelectGear` compares the engine speed that belongs to the car's speed with `shiftUp` and `shiftDown`, formulas in [ai.md](ai.md#gears). For the player ([car_input.cpp](../../src/car_input.cpp))
1.4 s must pass before a change in the other direction, and the reverse key works below 10 m/s.

## Steering

`UpdateSteering`, [car_physics.cpp](../../src/car_physics.cpp). `steer` runs from -1 (left) to 1.

    no key: steer *= pow(1 - tireCenteringSpeed, dt);   peak = 0
    key:    steer += (±1) * dt * ((1 - peak) * steeringSpeeds[0] + peak * steeringSpeeds[1]),  limited to ±1
            peak = largest |steer| since the last step without a key
    damage d of the wheel: left  steer * (1 - 0.5 d) - 0.25 d         right  steer * (1 - 0.5 d) + 0.25 d

An analog controller sets `steer` directly. The angle is this value times the lock; the lock depends on the sign of `steer`:

| | Left wheel | Right wheel |
|---|---|---|
| to the right (and 0) | `TireTurnAngleIn` | `TireTurnAngleOut` |
| to the left | `TireTurnAngleOut` | `TireTurnAngleIn` |

So the wheel on the inside of the curve has the "Out" angle. The keys `SteeringLimit` and `SteeringReduction` are read but nothing uses them: the lock does not depend on the speed.

**Camber**, with `st` = travel of the standing car:

    camber = CamberAngle + (length < st ? (st - length) / st * TravelUp : (length - st) / (suspMax - st) * TravelDown)

The up axis of the wheel is tilted by `camber` toward the middle of the car (negative = outward). For a solid rear axle instead: tilt of the axle `atan((y2 - y3) / (x2 - x3))` for both wheels, and `RearCamberAngle` with the
**opposite sign** (negative = toward the middle).

## Setups

Five steps 0 to 4, 2 is the default. Middle steps are means of their neighbours.

| Setup | Steps 0, 2, 4 |
|---|---|
| 0 tyres | file `tire<N>dynamics.ini` and block `Tire<N>` of the car; not a scale |
| 1 gears | ratio = second number times the first (short), times 1, times the third (long) |
| 2 suspension | rest length: the three numbers. Spring, roll bar, bump, rebound: second number times the first, times 1, times the third |
| 3 brake balance | front share: the three numbers of `BrakeBalance` |
| 4 steering | both angles times 0.75, 1, 1.25 |

## Collision with the stage

[car_body.cpp](../../src/car_body.cpp), [col_model.cpp](../../src/col_model.cpp). The triangles near the car are collected from a tree (box of the collision model, larger by 1 m, 1.5 m below);
the triangles of the car's collision model are tested against them, and each edge that cuts a triangle gives a contact. The normal is always that of the stage triangle.

`Respond` works with velocities, not depths. For each contact at `p` with normal `n` and lever `r = p - centre`:

    v    = vel + SpinVelocityAt(p);   used only if v . n < 0
    A    = n * (v . n)
    w    = per axis: A.i * A.i / (sum of A.i over all contacts with the same sign, size at least 0.001)
    pen  = -(w . n);            used only if > 0
    imp  = pen / (n . ((r x n) * inertia x r) + 1 / mass)
    normal impulse   = n * imp * elasticity[surface]

With one contact `pen` is the approach speed. The weights mean that many contacts do not add up. Elasticity 1 stops the approach, 2 is a full bounce.

    t, s             = direction and length of  v - v * (v . n)           no friction if s <= 0.001
    F                = imp / dt;   grip = bodyFriction[surface] * 9.81
    F                = F * (s / dt) / grip      if s / dt < grip
    F'               = F * (t.x² * cx + t.y² * cy + t.z² * cz)
    friction force   = -t * F' * bodyFriction[surface]

`cx, cy, cz` limit the sum of `F * t` over all contacts, for each axis and sign, to `mass * 9.81` (1 if the sum is smaller).

**`v - v * (v . n)` is an error of the original**; the part along the surface would be `v - n * (v . n)`. As `v . n` is a number, `t` is simply the direction of `v`, and `s = |v| * (1 + |v . n|)`. So the friction acts against the whole velocity,
also against the approach.

A contact with an approach speed `|v . n|` above `damageSpeedMin` is kept for the damage. Sparks need a surface that allows them and `s` above 3 m/s. `Integrate` runs at the end.

## Collision between cars

`CollideWithCar`, `ApplyCarCollisions` in [car_collision.cpp](../../src/car_collision.cpp): only cars within `sqrt(1000)` = 31.6 m whose boxes overlap; triangles of one car against the other.

- Each contact counts for both cars, with the normal of the other car's triangle. The velocity is the relative one times `own inverse mass / sum of both`: with equal masses half for each.
- `ResolveContacts` works like the first part of `Respond`, with `2 * pen` and without elasticity and friction.
- All pairs are tested first; the impulses are applied after that. The positions are not corrected.

## Damage

[car_damage.cpp](../../src/car_damage.cpp). A contact is kept when its approach speed (`strength`, m/s; for two cars the own share) is above `damageSpeedMin`, at most 256 at a time. `ProcessContacts` runs every 20 ms:

    k = clamp((strength - damageSpeedMin) / (damageSpeedMax - damageSpeedMin), 0, 1)          DamageSpeedRange, 1.5 and 7.0 in all shipped cars
    inner radius i = 0.2 k        outer radius o = 0.7 k + 0.1                                 metres
    amount = k inside i;  k * (3 - 2t) * t², t = (o² - d²) / (o² - i²), up to o;  0 beyond     d = distance

Nothing happens if damage is switched off, or after the finish of the race (a replay goes on).

| Part | Added per contact | Chance | Distance from |
|---|---|---|---|
| body | 0.005 k | always | any place |
| gearbox | 0.01 k | 64 / 256 | any place |
| wheel (springs) | 0.02 * amount | always | top of the spring |
| steering | 0.03 * amount, o times 1.5 | 40 / 128 | the wheel |
| brake | 0.02 * amount, o times 1.5 | 50 / 128 | the wheel |
| engine | 0.03 * amount | 35 / 128 | middle of the front of the body's box, 0.25 m inside, height 0 |
| drive shaft | 0.03 * amount | 64 / 128 | the middle line at the bottom of the box, along the whole length |

- All values stop at 1. When a brake has reached 1, the steering of that wheel is not damaged any more.
- Braking with more than half force while contacts are processed wears each brake by `0.0002 * brake`.
- The parts `brakes`, `wheels` and `steering` in menus and messages are `min(1, sum of the four wheels / 2)`.

**Effects of damage**

| Damage | Effect at 1 |
|---|---|
| body | drag + 40 % |
| engine | torque - 20 % |
| drive shaft | torque at the wheels - 20 % |
| gearbox | state 2 of a gear change takes 3.25 times as long; top gear lost from 0.9 |
| brake | - 70 % on that wheel, not for the handbrake |
| wheel | spring - 45 %, bump and rebound - 96 % |
| steering | half the angle, wheel turned outward by a quarter of the lock, more rolling drag, wheel wobbles by 5° (drawing only) |

More than 3 damaged parts can end a championship: [race-rules.md](race-rules.md#damage-messages-and-retirement). Repairs: [career.md](career.md#service).

**What is seen and heard**

- Shape: each vertex has a weight from 0 (whole) to 1 (shape of the `crash` model). A contact adds `amount` to the vertices around it; hood and trunk have their own meshes.
- Windows: a contact with `strength > 10`. With `s = strength * normal` in car axes: s.z < -10 front, s.z > 10 rear, s.x > 10 left, s.x < -10 right; all four if `strength > 35` or `|s.y| > 20`.
- Hood comes loose at s.z < -15, trunk at s.z > 15; above a strength of 25 `rand()` picks one of the two instead.
- Lights ([car_update_lights.cpp](../../src/car_update_lights.cpp)), once per frame: a lamp is broken when the weight of its mesh vertex is above 0.3. A brake light takes the rear light with it.
- Sounds: soft hit above 6, hard hit above 15 m/s, volume `strength / 30 * 127`. Impact of the force feedback: `clamp((strength - 3) / 20, 0, 1)`.
