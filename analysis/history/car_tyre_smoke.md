# Attempt history: src/car_tyre_smoke.cpp (formerly src/unk_479170.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4799f0 `float CarEmitterB::SpawnCore1(float scale, float age)`

Matched 2026-11-16 (slot study): slip/speed/lat are ONE float scratch `v` (as in SpawnCore2). Three separate floats get a lower count each, so the n1 home sorted below them instead of above.
Spawn core 1: emits one particle with a probability from the slips and the body speed.

## 0x479f60 `float CarEmitterB::SpawnCore2(float a, float b)`

Matched 2026-11-16 (FPU study): plain float j1, double j2, and the velocity.y store written twice so j1/j2 are evaluated at their definitions.
1368 vs 1376 bytes. Frame, SEH states, statics, ramps, TRANSFORM_POINT block, the three Vec3 calls and the
rand chain match. Open: n2/total land in esi/edi swapped (original total=esi, n2=edi), so the mix terms are
emitted r-first; the y-velocity temp lives at [ebp-0x20] (original reuses [ebp-0x14]) and the x jitter is not
spilled, so the j1/j2 order differs; pool-head store and final pops are scheduled differently.
Tried 2026-10-30 night: split mix, copy `local` before pool-pop stores, `t2 = n2 + n1` temp (57->29 insns); decl order, operand order, age/local order, yv split no better (swapping j1/j2 rand order scores 18 but changes behaviour). Still open: original pops the pool before s_car is loaded for the position copy, s_car reloaded after the rand result, esi/edi swap of total/n2 gone but jitter y/x merge differs.
Tried 2026-10-31 re-pass: SpawnCore3 recipe (pool pop first, int-copy of b, position copy after lifetime) 57->22 lines; volatile j1 + size store after z 9 insns; permute -r 40 best 4 but needs a reordered float multiply (not applied). Still open: yv/j1 stack slots (-0x14/-0x20) and j2 kept on FPU stack, final pop edi/esi order.
Tried 2026-11-11: the original spills the x jitter across the second rand() and keeps the y jitter on the x87 stack
(fld yv; fadd st,st(1); fstp; fstp st(0)); plain float locals let VC6 store x before the second rand(). Passing both
rand terms as by-value arguments of an inline helper forces the spill and fixes the function tail (5 insns, 1372
bytes) but evaluates the y term first; 40 helper signatures/bodies/returns did not give x-first with the spill.
2026-11-12: volatile write of j2 as well as j1 fixes the yv/j1 slots and the x-add order (9 -> 3 insns differ, 1369 -> 1378 bytes vs 1376); j2 should stay on the x87 stack (fadd st,st(1); fstp st(0)) but is spilled to [ebp+0xc]; non-volatile j2 variants (15) all store x before the second rand().
2026-11-15 r13 pass: 40 more j2 forms (non-volatile j2, comma/ternary, double, JitXY helper with by-value args) all 7-11 insns; the helper with args (jy,jx) in source order loses the spill, (jx,jy) evaluates y first. Kept the 2026-11-12 form (3 insns).
Spawn core 2 (tyre-slip dust): emission amount from slip, speed and lateral slip, one particle.

## The five SpawnCore functions: the tagged pool pop (resolved in iteration 358)

Around the five tag lines, moved from src/car_tyre_smoke.cpp on 2026-12-25 (iteration 358). Resolved by `g_particlePool.head = p->next; p->age = age;` and `int roll = rand() & 0xff; if (roll >= total / 2)`.

```cpp
    }
    Particle* p = g_particlePool.head;
    Particle* nx = p->next;
    // fakematch: 2026-12-24 (iteration 341): the start age is read here, before the pool head is stored. `p->age = age;` after the pool lines (also
    // through inline helpers, 40 forms) takes other registers: 22 instructions differ, 1 byte longer.
    int ab = *(volatile int*)&age;
    g_particlePool.head = nx;
...
    }
    Particle* p = g_particlePool.head;
    Particle* nx = p->next;
    // fakematch: 2026-12-24 (iteration 341): the start age is read here, before the pool head is stored. `p->age = b;` after the pool lines (also
    // through inline helpers, 40 forms) takes other registers: 22 instructions differ, 1 byte longer.
    int ab = *(volatile int*)&b;
    g_particlePool.head = nx;
...
    }
    Particle* p = g_particlePool.head;
    Particle* nx = p->next;
    // fakematch: 2026-12-24 (iteration 341): the start age is read here, before the pool head is stored. `p->age = b;` after the pool lines (also
    // through inline helpers, 40 forms) takes other registers: 22 instructions differ, 1 byte longer.
    int ab = *(volatile int*)&b;
    g_particlePool.head = nx;
...
    }
    Particle* p = g_particlePool.head;
    Particle* nx = p->next;
    // fakematch: 2026-12-24 (iteration 341): the start age is read here, before the pool head is stored. `p->age = b;` after the pool lines (also
    // through inline helpers, 40 forms) takes other registers: 22 instructions differ, 1 byte longer.
    int ab = *(volatile int*)&b;
    g_particlePool.head = nx;
...
    }
    Particle* p = g_particlePool.head;
    Particle* nx = p->next;
    // fakematch: 2026-12-24 (iteration 341): the start age is read here, before the pool head is stored. `p->age = b;` after the pool lines (also
    // through inline helpers, 40 forms) takes other registers: 22 instructions differ, 1 byte longer.
    int ab = *(volatile int*)&b;
    g_particlePool.head = nx;
...
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
        ownBounds.min.x = p->position.x;
        ownBounds.min.y = p->position.y;
        ownBounds.min.z = p->position.z;
// ----
            float sineSizeA = p->size;
            a += *up * (sineSizeA * EffectTables::sinCos[idx].y);
            float sineSizeB = p->size;
            b = *right * -(sineSizeB * EffectTables::sinCos[idx].y);
// ----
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
    alpha = (float)r * 0.0020703123882f + alpha;
    alpha = alpha * 0.5f;
// ----
    vel->x = v.x;
    vel->y = v.y;
    vel->z = v.z;
// ----
    v = (float)sqrt(s_body->vel.x * s_body->vel.x + s_body->vel.y * s_body->vel.y + s_body->vel.z * s_body->vel.z);
// ----
    pv->x = vel.x;
    pv->y = vel.y;
    pv->z = vel.z;
// ----
    v = (float)sqrt(s_body->vel.x * s_body->vel.x + s_body->vel.y * s_body->vel.y + s_body->vel.z * s_body->vel.z);
// ----
    pv->x = vel.x;
    pv->y = vel.y;
    pv->z = vel.z;
// ----
    v = (float)sqrt(s_body->vel.x * s_body->vel.x + s_body->vel.y * s_body->vel.y + s_body->vel.z * s_body->vel.z);
// ----
    pv->x = vel.x;
    pv->y = vel.y;
    pv->z = vel.z;
// ----
    v = (float)sqrt(s_body->vel.x * s_body->vel.x + s_body->vel.y * s_body->vel.y + s_body->vel.z * s_body->vel.z);
// ----
    pv->x = vel.x;
    pv->y = vel.y;
    pv->z = vel.z;
```

## 2026-12-28 (iteration 364): spellings replaced

`TyreSmoke::Update` 0x479250: SceneBounds::Extend for the written-out box growth.

`TyreSmoke::Render` 0x479530: the parentheses in the depth sum are gone. The loop reads the position through `const Vec3& pos` everywhere (depth and the four corners);
then the sum is exact in any order of its terms. With the reference in the depth sum only it is not.

## 2026-12-28 (audit of the replaced tags)

0x479530: `v[3].position = pos`, `c = a; c += b; d = a; d -= b;` in place of the components; exact. 0x479250: `ownBounds.max = p->position`; exact. The reference `pos` and the pointer `vel` are tagged.

## Notes moved from the source (2027-01-01)

### TyreSmoke::SpawnCore1 0x4799f0

```text
Spawn core 1: emits one particle with a probability of total / 512 and returns total / 255. total is the sum of three ramps of 0..256 (slip along
and across the wheel, speed of the car), at most 256; the ramps also give the opacity.
slip/speed/lat are ONE float scratch `v` (as in SpawnCore2); separate floats change the slot order.
History: analysis/history/car_tyre_smoke.md
In the five cores the pool lines and `p->age = age` are plain statements: the random number is a local of its own, which takes no
turn of the eax / ecx / edx rotor; read inside the condition it takes one, and every scratch register behind the pool is one off.
```

## 2027-01-01: two fakematch tags removed

`TyreSmoke::Update` 0x479250: plain member expressions in place of the pointer `vel` and the local `d`. The old lines:

```cpp
            Vec3* vel = &p->velocity;
            p->position += *vel * dt;
            float d = damp[row];
            vel->x = d * vel->x;
            vel->y = d * vel->y;
            vel->z = d * vel->z;
```

`TyreSmoke::Render` 0x479530: the reference `const Vec3& pos = p->position;` is gone; the depth is one sum of `p->position`. The operand order of these sums follows from the order in which the locals are declared. `Particle* p = particles;` stands in front of the vertex array,
and the loop is `for (; p; p = p->next)`.
With `for (Particle* p = particles; ...)` the same sum gives 8 differing bytes. CarParticles::Render, CarSparks::Render and ExhaustSmoke::Render have
the same form.
