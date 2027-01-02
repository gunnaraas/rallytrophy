# Attempt history: src/car_particles.cpp (formerly src/unk_47c460.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x47d500 `Particle* CarParticles::SpawnCoreB(float rate)`

Spawn core B: like core A with an integer 0..256 chance and no rate argument.
Rung 10 (2026-12-06): the same BODY_TRANSFORM() x87 block as core A (not BodyTransform: 1073 vs 1125 bytes);
`(float)fabs` puts `xor esi,esi` before the first compare; AddTo(v, ...) gives the original fld order.
Old history:
Was: not matching (1073 vs 1125 bytes), marker RALLYTROPHY 0x47d500
The original transforms the point with a hand-written x87 block (it saves ebx for it and keeps all nine
products on the FPU stack); BodyTransform compiles to a shorter sequence (1073 vs 1125 bytes), the rest of the
function lines up. local is copy-constructed from the car position (as in cores A and C).

Moved from the source on 2026-12-25 (iteration 361); an unused helper, no caller left.

```cpp
// Body-local point -> world: point * rotation rows (m, row vectors) + translation.
inline void BodyTransform(Vec3* out, const Vec3* in, const float* m, const Vec3* t)
{
    out->x = in->x * m[0] + in->y * m[4] + in->z * m[8] + t->x;
    out->y = in->x * m[1] + in->y * m[5] + in->z * m[9] + t->y;
    out->z = in->x * m[2] + in->y * m[6] + in->z * m[10] + t->z;
}
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
            v[0].position.x = p->position.x;
            v[0].position.y = p->position.y;
            v[0].position.z = p->position.z;
// ----
            v[1].position.x = p->position.x;
            v[1].position.y = p->position.y;
            v[1].position.z = p->position.z;
// ----
            v[2].position.x = p->position.x;
            v[2].position.y = p->position.y;
            v[2].position.z = p->position.z;
// ----
        v = (float)sqrt(s_body->vel.x * s_body->vel.x + s_body->vel.y * s_body->vel.y + s_body->vel.z * s_body->vel.z);
// ----
        v = (float)sqrt(s_body->vel.x * s_body->vel.x + s_body->vel.y * s_body->vel.y + s_body->vel.z * s_body->vel.z);
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
    Particle* nx = p->next;
    g_particlePool.head = nx;
// ----
    const float* trans = (const float*)&s_body->position;
    const float* mat = s_body->local.m;
    const float* in = (const float*)&local;
    float* out = (float*)&p->position;
    X87XformT(out, in, mat, trans);
```

## 2026-12-28 (iteration 364): spellings replaced

`CarParticles::Update` 0x47c5a0: AddTo and the local FloatBelow are gone; raw integer compare of age and lifetime, `+=`, whole assignment of the first position to both
corners of the box, SceneBounds::Extend.

`CarParticles::SpawnCoreA` 0x47cd60: the four operand locals of the transform are gone and `p->velocity = v` is whole. The cause is a symbol count: with `s_body->local.m`
one operand order (`fld [eax]; fadd [esi+0x1c]`) is reversed, with the matrix through BODY_RIGHT it is right. Tag kept.

2026-12-28 (iteration 365): `CarParticles::SpawnCoreA` 0x47cd60: with `s_body->local.m` the 4 bytes differ with each of 13 shifts from 0 to 1024 more symbols in front, so the number of symbols is
not the cause given above.

## Notes moved from the source (2027-01-01)

### CarParticles::Update 0x47c5a0

```text
VC6 loads const float objects from memory instead of folding them, which
the guarded function statics below (1 / (hi - lo)) rely on.
RAND_SCALE (1.0f / 32767.0f, 0x4e22b4) is kInv32767: one static serves both.
kInv32767 (0x4e22b4) scales a whole rand() to 0..1 (masked random numbers have their own factors); the literal 0x4e23a4 is the division by 35 in
three cores.
```

### CarParticles::SpawnCoreA 0x47cd60

```text
Spawn core A: emits a particle under the wheel with a probability of rate * chance / 256. chance is the sum of three ramps (slip along
and across the wheel, speed of the car), and 256 when one of them is at its end.
One shared float t for slip/speed/lat fixes the stack homes; copy-constructing local from the wheel position
(not three field stores) places the delayed push edi.
```

### CarParticles::SpawnCoreC 0x47dc10

```text
Spawn core C: like core A, thrown higher with the speed of the car, and sideways only away from the car.
local is copy-constructed from the wheel position (places the delayed push edi); side is
accumulated (side = slipLat; side *= r2; side *= 0.15f), which loads slipLat before r2.
```

### CarParticles::SpawnCoreD 0x47e240

```text
Spawn core D: like core C, but thrown less high.
The body speed is accumulated in f itself from three named component locals (vz, vy, vx;
f = vz*vz; f += vx*vx; f += vy*vy; then sqrt in place): this keeps x and y on the FPU stack across fsqrt as
the original does. The x/y jitter goes through a Vec3 jit local as in cores A, C and E.
```

### CarParticles::SpawnCoreE 0x47e8f0

```text
Spawn core E (splashes): like core D without the y damping and the second force term, but thrown as high as in core C and always outwards.
The x/y jitter goes through a Vec3 jit local as in cores A and C: that keeps the x jitter spilled across the
second rand() and gives the original's x operand order.
```

## 2027-01-01: plainer spelling

`CarParticles::Render` 0x47c8a0: the depth is one sum; `c`, `d` and `v[3].position` are set as whole vectors. The operand order of these sums follows from the order in which the locals are declared. `Particle* p = particles;` stands in front of the vertex array,
and the loop is `for (; p; p = p->next)`. The old lines:

```cpp
    for (Particle* p = particles; p; p = p->next) {
        float depth = p->position.y * m[6] + p->position.z * m[10]; depth += p->position.x * m[2]; depth += m[14];
            c.x = a.x + b.x;
            c.y = a.y + b.y;
            c.z = a.z + b.z;
            d.x = a.x - b.x;
            d.y = a.y - b.y;
            d.z = a.z - b.z;
            v[3].position.x = p->position.x;
            v[3].position.y = p->position.y;
            v[3].position.z = p->position.z;
```

`CarParticles::SpawnCoreA` 0x47cd60: the tag stays. 5040 forms were searched from the plain text without an exact one (best: 2 steps away). All five cores
are exact when they all read the row through `&BODY_RIGHT.x`, but only this one needs it; `right.x` gives 4 differing bytes.

## 2027-01-01: SpawnCoreA 0x47cd60, tag retired

The transform of the spawn point is the inline X87XformT, as in the sibling cores, and the two slip velocities are read through the existing
accessors `s_wheel->LonSlipVelocity()` and `LatSlipVelocity()`, as cores D and E do. The order of the operands in the x87 products turns with the
number of inline expansions in the function: of 2048 combinations of member and accessor at the eleven places 432 are exact.
