# Attempt history: src/exhaust_smoke.cpp (formerly src/unk_478020.cpp)

Moved verbatim from the source comments of functions that are now exact.

## 0x4786a0 `void ExhaustSmoke::Emit(const Vec3* pos, const Vec3* vel, float throttle, float step, float age)`

405 vs 405 bytes; 3 differing bytes (was 415 / ~260, then 407 / 192): only `pop edi` comes one slot late (after the first
`fsub [eax]` after the operator* call instead of before it).
Was: 407 vs 405 bytes; 192 differing bytes (was 415 / ~260). Original scales velocity as `fld st0; fmul [edi]` (drag kept on the x87 stack as an
expression temp) and interleaves the pos/vel int copies differently; we reload velocity first and use an extra ebp.
Tried: ScenePoint copies (fld/fst), Vec3 copies, Vec3* v cursor, drag*v / v*drag, pow() repeated per component, double drag.
2026-12-04: float drag with `drag * v->x` (keeps drag on the x87 stack: `fld st0; fmul [edi]` now matches), position copied per
component (drops the extra lea/ebx/ebp), inline literals instead of kSmoke* statics (fixes fld/fadd operand order). Left: velocity
copy goes through ecx=edi (extra mov), operator*/push order, a few stack-store schedule differences. Tried ~70 variants: statement
order permutations, Vec3/ScenePoint/component copies, helper scale fns, double/long double drag, const r locals.
2026-12-05 (rung 10): 407/192 -> 405/3. Position and velocity copied with the file's Set() helper, velocity AFTER `lifetime` (stores
through edi, no `mov ecx,edi`, no forwarding into the drag multiply), size as `r1 * 0.05f + 0.05f` (VC6 factors it to
the original's fadd 1 / fmul 0.05 but schedules it like the original), alphaScale's 0.1f is the pooled literal 0x4e139c,
not kDamp. pop edi resisted: tail statement orders, SubBy/-=/ScenePoint/named temps, dummy stores, v reference/pointer.
2026-12-05 (math.h f-wrapper sweep): powf instead of (float)pow: 3 -> 26 bytes; not kept.
2026-12-06 (rung 10, fresh eyes): still 405/3. Also no effect: plain p->velocity.x per component (no v cursor; 11 differ), named Vec3 temp / const ref / declare-then-assign of the scaled velocity (409/64, 469/300), `(*v) * step`, v->operator*(step), SubBy(position, *v * step) (all 3).
2026-12-08 (rung 1, iteration 65-69 levers, ~24 compiles): still 405/3. No effect: block scopes around the drag / position update, `*v * step` / pointer / reference Vec3 targets, SubBy helper, const Particle* p, popped-head local, pow(kDamp, p->age), step copied to a local, tail orders (size before/after the list link: 3, or 53-100 worse), color store moved. `pop edi` stays one slot late.
2026-12-08 (rung 2, NOTES 73/74/77/78 levers, ~30 compiles): still 405/3. No effect: int-indexed SubAt/Sub3/SubV helpers for the position update (whole or per component: 3, 9 or 58-66), first-component temps (px/x/dx: 77-103), Damp/Advance/Grav inline helpers, `size = size - ...` forms, SubXY/SubZ split, const-ref temp, update moved after the list link (65). `pop edi` stays one slot late.
2026-12-08 (rung 7, ~13 compiles): EXACT. Spin as `(1.0f - 2.0f * r3) * 64.0f` (source form the original had: `fadd st,st` came from 2*r3, not r3 + r3). Earlier cases: const drag, Vec3& v, v->x * drag, double pow args, Vec3* v declared first, stores reordered: no effect.

Moved from the source on 2026-12-25 (iteration 361); an unused helper, no caller left.

```cpp
// position -= delta (component-wise, reading the temporary in place).
inline void SubBy(Vec3& a, const Vec3& b)
{
    a.x = a.x - b.x;
    a.y = a.y - b.y;
    a.z = a.z - b.z;
}
```

Moved from the source on 2026-12-25 (iteration 361); ClearVector removed, a plain Vec3 assignment (same bytes)

```cpp
// Zeroes a vector.
static inline void ClearVector(Vec3& v)
{
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
}
```

Moved from the source on 2026-12-25 (iteration 361); MoveBy removed, Vec3::operator+= (same bytes)

```cpp
// position += delta, with the operand order the original compiled (b + a per component).
inline void MoveBy(Vec3& a, const Vec3& b)
{
    a += b;
}
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    ClearVector(ownBounds.center);
// ----
    a.x = b.x;
    a.y = b.y;
    a.z = b.z;
// ----
            MoveBy(p->position, *vel * dt);
            vel->x = damp * vel->x;
            vel->y = damp * vel->y;
            vel->z = damp * vel->z;
// ----
    v->x = drag * v->x;
    v->y = drag * v->y;
    v->z = drag * v->z;
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
    a.x = b.x + a.x;
    a.y = b.y + a.y;
    a.z = b.z + a.z;
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
    Vec3* v = &p->velocity;
// ----
    *v *= drag;
```

2026-12-28 (iteration 364): Update 0x4780f0: `p->position += p->velocity * dt; p->velocity *= damp;` and FloatBelow replace the component lines and the pointer. Render 0x478220: `normal.Set`; the depth keeps its pointer (6 bytes otherwise). The replaced lines:

```cpp
        if (*(int*)&p->age < *(int*)&p->lifetime) {
            // fakematch: 2026-12-25 (iteration 363, untagged until now): the pointer; with p->velocity at the two places 4 bytes differ.
            Vec3* vel = &p->velocity;
            p->position += *vel * dt;
            *vel *= damp;
            p->rotation = dt * p->spin + p->rotation;
            p->size = dt * p->gravity + p->size;
            p->age = (dt + dt) + p->age;
    v[0].normal.x = 0;
    v[0].normal.y = 0;
    v[0].normal.z = 0;
    v[1].normal.x = 0;
    v[1].normal.y = 0;
    v[1].normal.z = 0;
    v[2].normal.x = 0;
    v[2].normal.y = 0;
    v[2].normal.z = 0;
    v[3].normal.x = 0;
    v[3].normal.y = 0;
    v[3].normal.z = 0;
        // fakematch: 2026-12-25 (iteration 361, untagged until now): the pointer is read once; p->position.y gives 8 differing bytes.
```

## Notes moved from the source (2027-01-01)

### ExhaustSmoke::Render, 0x478220

The depth's y term reads through pp and the z and x terms through p->position; that mix decides whether the x term
is emitted as fld pos.x / fmul m[2] or the reverse.

### ExhaustSmoke::Emit, 0x4786a0

Matches with `2.0f * r3` in the spin (`fadd st,st`; `r3 + r3` leaves pop edi one slot late), velocity copied
with the position stored after `lifetime`, drag kept on the x87 stack (`drag * v->x`), size as `r1 * 0.05f + 0.05f`.

## 2027-01-01: fakematch tag removed

`ExhaustSmoke::Render` 0x478220: the pointer `pp` is gone; the depth is one sum of `p->position`. The operand order of these sums follows from the order in which the locals are declared. `Particle* p = particles;` stands in front of the vertex array,
and the loop is `for (; p; p = p->next)`. ViewDepth() gives 2 or 6 differing bytes
there. The old lines:

```cpp
    for (Particle* p = particles; p; p = p->next) {
        Vec3* pp = &p->position;
        float depth = pp->y * m[6] + p->position.z * m[10] + p->position.x * m[2] + m[14];
```
